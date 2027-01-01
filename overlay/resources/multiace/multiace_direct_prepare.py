#!/usr/bin/env python3
"""MultiACE direct launch helper for the durable Snapmaker Orca slicer.

Step 3: print without the Preflight confirmation. This helper is part
of the slicer (bundled interpreter, no plugin, no user Python needed).
It does exactly what the proven MultiACE U1 Pro path does:

1. read printer state + livedata (read-only), refuse when busy;
2. fetch the printer's own Preflight code read-only
   (GET /multiace/api/preflight/pysrc), verify it statically
   (size caps, required functions/parameters) before running anything;
3. run its rewrite_pipeline locally with the user's assignment
   (remap_override in Multi, head_assignment in Head), so the ACE
   load/unload/swap commands written into the file are the printer's
   own, following the installed multiACE version;
4. prepend launch options (Nivellement / Dynamic flow / Timelapse);
5. verify the prepared file (size, multiACE mark or no ACE need,
   used slots all present);
6. re-check spools unchanged, send launch prefs from the file mark
   (refusal = nothing launched);
7. upload to Moonraker with print=true (.ufp + thumbnail entry for
   big files), verify print_started.

No multiACE/firmware setting is touched beyond the launch options the
user just checked. Any failure before the upload leaves the step 2
confirmation path available (fallback_inbox=true in the result).
An unknown upload outcome is never retried blindly.

Usage: python multiace_direct_prepare.py <job.json> <result.json>
Job: {host, name, gcode_path, mode, assignment:[{kind,unit,slot,head,
ready}], options:{bed_leveling,dynamic_flow,timelapse}, work_dir,
send_only}
Result: {ok, stage, error, fallback_inbox, print_started, send_only,
waiting, queued, queue_path, autoload}
Exit: 0 launched (or sent waiting, send_only), 2 failed before upload
(fallback possible), 3 failed with unknown/unsafe outcome (do not
resend blindly).

Rev13 (Fabrice 2026-12-30, Head 7 photos + "au moment impression
aussi, si on veut même bobine plusieurs couleurs"): the same
spool may be chosen for several present colors, in Sync Match
Mapping and on the print page. Direct launch and send-without-
printing keep the exchanges correct by collapsing, BEFORE the
printer code runs, every filament that shares a spool onto the
first filament chosen for that spool: its tool references
(T<t>, M104/M109 T<t>) in a prepared COPY point at the
representative filament, and the assignment handed to the
printer code marks it unused -- exactly the proven shape of a
filament not used on the plate. The printer code therefore only
ever sees an injective assignment, loads the shared spool once,
and generates no swap between two colors on the same spool
(the sliced wipe/purge moves stay, harmless). In Normal mode
the tool references of the copy point at the chosen feeder head
instead (duplicate feeder included). Any other tool reference
to a remapped filament (AMS M62x, ACE_ commands, macro
parameters...) refuses before upload rather than sending a
wrong file. No duplicate = the validated rev12 path, byte for
byte (original file, no copy). The original sliced file is
never modified.

Rev11 (Fabrice: "envoyer sans imprimer, en attente"): job
send_only=true runs the exact same preparation (assignment and
options baked into the prepared file, explicit prefs line even when
every option is off) then uploads to Moonraker with print=false:
the file waits on the printer, nothing starts, and it can be
launched later from the printer screen or Fluidd. Differences, and
only these: no busy refusal (sending the next file while one prints
is the point), no launch-prefs POST (that would touch the current
printer state; the options live in the file), upload print=false,
print_started must NOT be true, progress ends waiting -> done.
Without send_only the behaviour is exactly the validated rev9/rev10
direct launch.

Rev16 (Fabrice: waiting file must be visible in the MultiACE site
Print Hub / Queue AND on the printer, not only in Moonraker files):
send_only now registers the SAME prepared file in the origin
Print Hub queue, exactly like the proven MultiACE U1 Pro enqueue
path: upload the prepared file (assignment, explicit options line
and thumbnail kept, .ufp thumbnail entry for big files) into
gcodes/multiace_queue/<hash>_<name> with print=false, then
POST /multiace/api/queue {filename, path, used_slots, mode,
estimate, swaps}. One upload, one registration, never a second
send: a definite queue refusal (HTTP answer) deletes the uploaded
queue file and reports a clear retryable error; an unknown queue
outcome deletes nothing, retries nothing, and tells the user to
check Print Hub first. Launching later from Print Hub rechecks
the spools (origin behaviour). No multiACE/firmware setting is
touched: no prefs POST, no inbox deposit (that would need a new
Preflight and lose the chosen assignment/options).

Rev18 (real rev16 return: Print Hub OK, but the file was only in
Print Hub, not in the printer files): the origin queue contract
requires the registered file under gcodes/multiace_queue/, which
the stock printer file list does not show (root only). One
physical file therefore cannot be both places. The same prepared
bytes are now deposited in the two linked places, same target
name, both print=false, nothing ever starts: first the root copy
gcodes/<name> (visible in the printer files, rev11 proven), then
the queue copy gcodes/multiace_queue/<hash>_<name> registered in
Print Hub (rev16 proven, spool recheck on launch there). Same
name = same prepared job; launch from Print Hub OR from the
printer files, never both. Any definite failure after the root
copy deletes both copies and leaves nothing waiting (retryable);
an unknown queue outcome deletes/retries nothing and says to
check Print Hub and the printer files first.

Rev9: the job may carry progress_path + cancel_path. Progress is
written atomically as {stage, sent, total} (spools, prepare, prefs,
upload with real bytes, starting, done) so the print page shows a
live bar instead of a blocking "do not close" message. Cancel is a
flag file checked only before the upload starts: once the upload
begins it is never interrupted, so the outcome is never made unknown
by a cancel. Both paths are optional; without them behaviour is
exactly the validated rev8 direct launch.
"""
import ast
import base64
import hashlib
import importlib.util
import json
import os
import re
import shutil
import sys
import tempfile
import time
import urllib.error
import urllib.parse
import urllib.request
import uuid
import zipfile

MAX_SOURCE = 4 * 1024 * 1024
UFP_MIN = 2 << 20
UFP_MODEL = "/3D/model.gcode"
UFP_THUMB = "/Metadata/thumbnail.png"
MARKERS = ("; multiACE processed:", "; multiACE auto-load:")
NEEDS = {
    "parse_meta": ("pp", "line_iter"),
    "build_report": ("slicer_colors", "slicer_types", "num_aces",
                     "plan_proxy", "live_slots", "head_ctx", "token",
                     "filename", "size", "meta"),
    "rewrite_pipeline": ("src_path", "tmp_a", "tmp_b", "slicer_colors",
                         "slicer_types", "num_aces", "live_slots",
                         "head_ctx", "mode", "meta"),
}
ACE_NEED = re.compile(
    r"^(?:ACE_(?:SWAP_HEAD|BG_SWAP|LOAD_HEAD|CUT_HEAD)\b|T(?:[4-9]|[1-9]\d+)\s*(?:;|$))")
THUMB_RE = re.compile(
    rb"; thumbnail begin (\d+)x(\d+) (\d+)\n"
    rb"((?:; [A-Za-z0-9+/=]+\n)+); thumbnail end\n")


class DirectError(Exception):
    def __init__(self, message, fallback=True, stage="prepare",
                 http_status=None):
        super().__init__(message)
        self.fallback = fallback
        self.stage = stage
        self.http_status = http_status


def service_absent(error):
    """Rev48/49: 404, or a 200 unreadable page (stock U1 without
    ACE/paxx12, field photo 2027-01-01) = multiACE service not
    installed, not a service that is down (502/timeout keep the
    old refusal). Only Normal-mode callers use this fallback."""
    return getattr(error, "http_status", None) == 404 or \
        "a répondu 404" in str(error) or \
        "illisible" in str(error)


def log(stage, message=""):
    print("STAGE %s %s" % (stage, message), flush=True)


class Progress:
    """Atomic progress file for the print page bar (rev9).

    Writing must never break a launch: every error is swallowed.
    Upload byte updates are throttled (0.25 s / 1 % steps)."""

    def __init__(self, job):
        self.path = (job or {}).get("progress_path") or None
        self.cancel_path = (job or {}).get("cancel_path") or None
        self.send_only = (job or {}).get("send_only") is True
        self._last_write = 0.0
        self._last_pct = -1

    def write(self, stage, sent=-1, total=-1, force=False):
        log(stage)
        if not self.path:
            return
        now = time.monotonic()
        if stage == "upload" and total and total > 0 and sent >= 0:
            pct = int(100 * sent / total)
            if not force and pct == self._last_pct \
                    and now - self._last_write < 0.25:
                return
            self._last_pct = pct
        elif not force and now - self._last_write < 0.05:
            return
        self._last_write = now
        try:
            tmp = self.path + ".tmp"
            with open(tmp, "w", encoding="utf-8") as f:
                json.dump({"stage": stage, "sent": sent, "total": total}, f)
            os.replace(tmp, self.path)
        except Exception:
            pass

    def upload_bytes(self, sent, total):
        self.write("upload", sent, total)

    def check_cancel(self):
        """Safe cancel point: only ever called before the upload."""
        if self.cancel_path and os.path.exists(self.cancel_path):
            raise DirectError(
                "annulé avant envoi : rien n'a été %s"
                % ("envoyé" if self.send_only else "lancé"),
                fallback=True, stage="cancelled")


# Set by run() so main() can report failed/cancelled progress too.
_PROGRESS = None


# --- host guard: LAN private + Tailscale + .local/.ts.net only --------
def host_allowed(raw):
    host = str(raw or "").strip()
    if "://" in host:
        host = host.split("://", 1)[1]
    host = host.rsplit("@", 1)[-1].split("/", 1)[0]
    if ":" in host:
        name, _, port = host.rpartition(":")
        if not port.isdigit():
            return None
        host = name
    low = host.lower()
    if low.endswith(".local") or low.endswith(".ts.net"):
        return host
    parts = low.split(".")
    if len(parts) != 4 or not all(p.isdigit() and 0 <= int(p) <= 255
                                  for p in parts):
        return None
    a, b = int(parts[0]), int(parts[1])
    if a == 10 or (a == 172 and 16 <= b <= 31) or (a == 192 and b == 168):
        return host
    if a == 100 and 64 <= b <= 127:  # Tailscale CGNAT range
        return host
    return None


class _NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *args, **kwargs):
        return None


_OPENER = urllib.request.build_opener(_NoRedirect)


class Printer:
    def __init__(self, host):
        self.host = host
        self.origin = "http://" + host
        self.base = self.origin + "/multiace/api"

    def _open(self, method, url, data=None, headers=None, timeout=30):
        req = urllib.request.Request(url, data=data, method=method,
                                     headers=headers or {})
        try:
            with _OPENER.open(req, timeout=timeout) as resp:
                return resp.status, resp.read()
        except urllib.error.HTTPError as e:
            body = e.read() if hasattr(e, "read") else b""
            raise DirectError("la U1 a répondu %s sur %s" % (e.code, url),
                              stage="network",
                              http_status=e.code) from e
        except Exception as e:
            raise DirectError("U1 injoignable (%s)" % e,
                              stage="network") from e

    def get_json(self, path, timeout=30, tries=1):
        last = None
        for i in range(tries):
            try:
                _status, raw = self._open("GET", self.base + path,
                                          timeout=timeout)
                try:
                    return json.loads(raw.decode("utf-8"))
                except ValueError:
                    raise DirectError(
                        "réponse illisible de la U1 sur %s" % path,
                        stage="network", http_status=_status)
            except DirectError as e:
                last = e
                if "a répondu" in str(e):
                    raise
                time.sleep(1.5 * (i + 1))
        raise last

    def post_json(self, path, value, timeout=60):
        data = json.dumps(value).encode("utf-8")
        _status, raw = self._open(
            "POST", self.base + path, data=data,
            headers={"Content-Type": "application/json"}, timeout=timeout)
        try:
            return json.loads(raw.decode("utf-8"))
        except ValueError:
            # Rev49: a stock U1 answers prefs/queue with an
            # unreadable 200 page; that is not an ok. Normal
            # callers fall back (options line / printer files),
            # ACE callers keep refusing.
            raise DirectError(
                "réponse illisible de la U1 sur %s" % path,
                stage="network", http_status=_status)

    def state(self):
        return self.get_json("/state", timeout=8)

    def livedata(self):
        live = self.get_json("/preflight/livedata", timeout=30, tries=3)
        if not isinstance(live, dict) or not isinstance(
                live.get("live_slots"), list):
            raise DirectError("réponse livedata illisible")
        return live

    def check_free(self, mode=None):
        if mode == "normal":
            # Rev48 standard sans ACE: no multiACE state to read,
            # busy comes from Moonraker print_stats (read-only).
            _status, raw = self._open(
                "GET",
                self.origin + "/printer/objects/query?print_stats",
                timeout=8)
            try:
                stats = ((json.loads(raw.decode("utf-8")) or {})
                         .get("result") or {}).get("status") or {}
                ps = str((stats.get("print_stats") or {})
                         .get("state") or "").lower()
            except Exception:
                ps = ""
            if ps in ("printing", "paused"):
                raise DirectError("la U1 est occupée (%s), rien lancé"
                                  % ps, stage="check")
            return {"printer_state": ps}
        st = self.state()
        ps = str(st.get("printer_state") or "").lower()
        if ps in ("printing", "paused") or st.get("swap_in_progress"):
            raise DirectError("la U1 est occupée (%s), rien lancé"
                              % (ps or "échange en cours"), stage="check")
        return st

    def remote_size(self, rel):
        try:
            url = (self.origin + "/server/files/metadata?filename="
                   + urllib.parse.quote(rel))
            _s, raw = self._open("GET", url, timeout=8)
            meta = (json.loads(raw.decode("utf-8")) or {}).get("result") or {}
            v = meta.get("size")
            return v if isinstance(v, int) and not isinstance(v, bool) else None
        except Exception:
            return None

    def delete_printer_file(self, rel_path):
        """Best-effort Moonraker delete of one gcodes file (rev16
        queue refusal cleanup, same contract as the Pro path)."""
        url = (self.origin + "/server/files/gcodes/"
               + urllib.parse.quote(rel_path, safe="/"))
        try:
            req = urllib.request.Request(url, method="DELETE")
            with _OPENER.open(req, timeout=30) as resp:
                resp.read()
            return True
        except Exception:
            return False

    def upload_start(self, path, name, progress=None, start_print=True,
                     folder=None):
        """Moonraker upload, .ufp for big files. start_print=True is
        the validated direct launch (print=true); False is rev11
        send-without-printing (print=false, file waits, nothing
        starts). folder (rev16) is the gcodes subfolder, used only
        for the MultiACE queue dir. Returns the parsed response;
        raises DirectError."""
        size = os.path.getsize(path)
        if size < UFP_MIN:
            return self._upload_plain(path, name, progress, start_print,
                                      folder)
        stem = re.sub(r"\.(gcode|gco|g)$", "", name, flags=re.IGNORECASE)
        tmp = tempfile.mkdtemp(prefix="multiace_ufp_")
        try:
            ufp = os.path.join(tmp, "envoi.ufp")
            try:
                zsize = make_ufp(path, ufp, progress)
            except Exception:
                return self._upload_plain(path, name, progress,
                                          start_print, folder)
            if zsize > size * 0.9:
                return self._upload_plain(path, name, progress,
                                          start_print, folder)
            try:
                resp = self._upload_plain(ufp, stem + ".ufp", progress,
                                          start_print, folder)
            except DirectError as e:
                if e.stage != "upload_http":
                    raise  # unreachable/unknown: never a second send
                return self._upload_plain(path, name, progress,
                                          start_print, folder)
            r = resp.get("result") if isinstance(resp, dict) else None
            r = r if isinstance(r, dict) else (resp if isinstance(resp, dict) else {})
            if r.get("print_started") is True or r.get("print_queued"):
                return resp
            rel = str((r.get("item") or {}).get("path") or "")
            if not rel.lower().endswith(".gcode"):
                rel = ((folder + "/") if folder else "") + re.sub(
                    r"[\x00-\x1f\x7f\"\\/]", "_", stem)[-174:] + ".gcode"
            if self.remote_size(rel) == size:
                return resp
            # Not unzipped (or not whole) and not started: plain send,
            # same recovery as the proven Pro path. In send_only the
            # plain send is print=false too: still nothing starts.
            return self._upload_plain(path, name, progress, start_print,
                                      folder)
        finally:
            shutil.rmtree(tmp, ignore_errors=True)

    def _upload_plain(self, path, name, progress=None, start_print=True,
                      folder=None):
        name = os.path.basename(name or path)
        if not re.search(r"\.(gcode|gco|g|ufp)$", name, re.IGNORECASE):
            name += ".gcode"
        safe = re.sub(r"[\x00-\x1f\x7f\"\\/]", "_", name)[-180:]
        boundary = "----MultiACEU1" + uuid.uuid4().hex
        head = ("--%s\r\nContent-Disposition: form-data; name=\"print\"\r\n"
                "\r\n%s\r\n"
                % (boundary, "true" if start_print else "false")
                ).encode("ascii")
        head += ("--%s\r\nContent-Disposition: form-data; name=\"root\"\r\n"
                 "\r\ngcodes\r\n" % boundary).encode("ascii")
        if folder:
            if not re.fullmatch(r"[A-Za-z0-9_\-]{1,40}", folder):
                raise DirectError("dossier d'envoi invalide",
                                  stage="check")
            head += ("--%s\r\nContent-Disposition: form-data; "
                     "name=\"path\"\r\n\r\n%s\r\n"
                     % (boundary, folder)).encode("ascii")
        head += ("--%s\r\nContent-Disposition: form-data; name=\"file\"; "
                 "filename=\"%s\"\r\nContent-Type: application/octet-stream"
                 "\r\n\r\n" % (boundary, safe)).encode("utf-8")
        tail = ("\r\n--%s--\r\n" % boundary).encode("ascii")
        size = os.path.getsize(path)

        def body():
            yield head
            sent = len(head)
            total = len(head) + size + len(tail)
            with open(path, "rb") as f:
                while True:
                    chunk = f.read(1 << 20)
                    if not chunk:
                        break
                    sent += len(chunk)
                    if progress:
                        progress(sent, total)
                    yield chunk
            yield tail

        headers = {"Content-Type": "multipart/form-data; boundary=" + boundary,
                   "Content-Length": str(len(head) + size + len(tail))}
        req = urllib.request.Request(self.origin + "/server/files/upload",
                                     data=body(), method="POST",
                                     headers=headers)
        try:
            with _OPENER.open(req, timeout=1800) as resp:
                raw = resp.read()
        except urllib.error.HTTPError as e:
            raise DirectError("envoi refusé par la U1 (%s)" % e.code,
                              stage="upload_http") from e
        except Exception as e:
            # Outcome unknown: the file may have arrived (and, only
            # when start_print, started). Never resend blindly.
            if start_print:
                msg = ("envoi interrompu (%s) : vérifie l'écran de la "
                       "U1 avant de relancer, ne renvoie pas à "
                       "l'aveugle" % e)
            else:
                msg = ("envoi interrompu (%s) : vérifie les fichiers "
                       "sur l'écran de la U1 avant de renvoyer, ne "
                       "renvoie pas à l'aveugle ; cet envoi ne lance "
                       "pas l'impression" % e)
            raise DirectError(msg, fallback=False,
                              stage="upload_unknown") from e
        try:
            return json.loads(raw.decode("utf-8"))
        except ValueError:
            return {"ok": True}


def verify_upload(resp, send_only):
    """Rev11: a waiting send must NOT have started (or queued for
    automatic printing). Anything else keeps the print_started check
    exactly as validated."""
    if not send_only:
        return print_started(resp)
    r = resp.get("result") if isinstance(resp, dict) else None
    r = r if isinstance(r, dict) else (resp if isinstance(resp, dict) else {})
    if r.get("print_started") is True:
        raise DirectError(
            "la U1 a lancé l'impression alors que l'envoi était sans "
            "imprimer : vérifie son écran",
            fallback=False, stage="launch")
    if r.get("print_queued"):
        raise DirectError(
            "la U1 a mis le fichier dans sa file d'impression "
            "automatique alors que l'envoi était sans imprimer : "
            "vérifie son écran",
            fallback=False, stage="launch")
    return True


def print_started(resp):
    r = resp.get("result") if isinstance(resp, dict) else None
    r = r if isinstance(r, dict) else (resp if isinstance(resp, dict) else {})
    if r.get("print_started") is False:
        raise DirectError(
            "la U1 a reçu le fichier mais ne l'a pas lancé%s : lance-le "
            "depuis son écran ou Fluidd"
            % (" (mis dans sa file d'attente)" if r.get("print_queued") else ""),
            fallback=False, stage="launch")
    return True


# --- Rev16: MultiACE Print Hub queue registration ---------------------
QUEUE_DIR = "multiace_queue"  # origin queue dir (Pro _enqueue contract)


def used_slots_for(core, final_path, assignment):
    """Slots the prepared file really uses, [[ace, slot], ...].

    Printer code first (same source the queue launch rechecks);
    assignment fallback; Normal / no ACE = []. Never invented."""
    if core is not None and hasattr(core, "used_ace_slots_file"):
        try:
            used = core.used_ace_slots_file(final_path)
            out = []
            for pair in used or []:
                ace, slot = int(pair[0]), int(pair[1])
                if 0 <= ace < 4 and 0 <= slot < 4 \
                        and [ace, slot] not in out:
                    out.append([ace, slot])
            return out
        except Exception:
            pass
    out = []
    for lane in assignment or []:
        if lane.get("kind") == "ace":
            pair = [int(lane["unit"]), int(lane["slot"])]
            if pair not in out:
                out.append(pair)
    return out


def enqueue_waiting(printer, final_path, name, mode, used_slots,
                    progress=None):
    """Waiting send visible in Print Hub AND printer files.

    Rev18: same prepared bytes, same target name, two linked
    places, both print=false, nothing starts: root copy
    gcodes/<name> first (printer files, rev11 proven), then queue
    copy multiace_queue/<hash>_<name> + one POST /multiace/api/
    queue (Print Hub, rev16 proven origin contract; the stock
    printer file list never shows the queue subfolder, real rev16
    return). Returns (queue_path, printer_path). Definite failure
    after the root copy: both copies deleted, clear retryable
    error, nothing left waiting. Unknown queue outcome: nothing
    deleted, nothing retried, check Print Hub + printer files."""
    target = os.path.basename(name or final_path)
    if not re.search(r"\.(gcode|gco|g)$", target, re.IGNORECASE):
        target += ".gcode"
    # 1) Root copy: visible in the printer files. print=false.
    resp = printer.upload_start(final_path, target, progress,
                                start_print=False, folder=None)
    verify_upload(resp, True)  # must not have started/queued to print
    r = resp.get("result") if isinstance(resp, dict) else None
    r = r if isinstance(r, dict) else (resp if isinstance(resp, dict)
                                       else {})
    root_rel = str((r.get("item") or {}).get("path") or "")
    if "/" in root_rel or not root_rel:
        # .ufp uploads unzip to <stem>.gcode at the root.
        root_rel = re.sub(r"\.(gcode|gco|g)$", "", target,
                          flags=re.IGNORECASE) + ".gcode"
        root_rel = re.sub(r"[\x00-\x1f\x7f\"\\/]", "_",
                          root_rel)[-180:]
    # 2) Queue copy + Print Hub registration (origin contract).
    upname = uuid.uuid4().hex[:12] + "_" + target
    try:
        resp = printer.upload_start(final_path, upname, progress,
                                    start_print=False,
                                    folder=QUEUE_DIR)
    except DirectError as e:
        if e.stage == "upload_http":
            printer.delete_printer_file(root_rel)
            raise DirectError(
                "envoi du fichier en attente refusé par la U1 "
                "(%s) : copie imprimante retirée, rien en attente, "
                "tu peux réessayer" % e,
                fallback=True, stage="queue") from e
        raise DirectError(
            "envoi en attente non confirmé (%s) : vérifie les "
            "fichiers de la U1 et Print Hub / Queue avant de "
            "renvoyer, ne renvoie pas à l'aveugle ; cet envoi ne "
            "lance pas l'impression" % e,
            fallback=False, stage="queue_unknown") from e
    verify_upload(resp, True)  # must not have started/queued to print
    r = resp.get("result") if isinstance(resp, dict) else None
    r = r if isinstance(r, dict) else (resp if isinstance(resp, dict)
                                       else {})
    rel = str((r.get("item") or {}).get("path") or "")
    if not rel.startswith(QUEUE_DIR + "/"):
        rel = QUEUE_DIR + "/" + re.sub(
            r"[\x00-\x1f\x7f\"\\/]", "_", upname)[-180:]
    body = {"filename": target, "path": rel,
            "used_slots": used_slots,
            # Origin vocabulary (Pro): head mode, else the slicer
            # plan; Normal has no ACE plan and registers as slicer
            # with no used slot.
            "mode": "head" if mode == "head" else "slicer",
            "estimate": None, "swaps": None}
    try:
        answer = printer.post_json("/queue", body, timeout=30)
    except DirectError as e:
        if mode == "normal" and service_absent(e):
            # Rev48 standard sans ACE: no Print Hub on this U1,
            # the printer-files copy is the waiting file. The
            # queue copy is removed, nothing starts by itself.
            printer.delete_printer_file(rel)
            return "", root_rel
        if "a répondu" in str(e):
            printer.delete_printer_file(rel)
            printer.delete_printer_file(root_rel)
            raise DirectError(
                "la file MultiACE (Print Hub) a refusé "
                "l'enregistrement (%s) : fichiers retirés, rien "
                "en attente, tu peux réessayer" % e,
                fallback=True, stage="queue") from e
        raise DirectError(
            "enregistrement dans la file MultiACE non confirmé "
            "(%s) : vérifie Print Hub / Queue sur le site "
            "MultiACE et les fichiers de la U1 avant de "
            "renvoyer, ne renvoie pas à l'aveugle ; cet envoi ne "
            "lance pas l'impression" % e,
            fallback=False, stage="queue_unknown") from e
    if isinstance(answer, dict) and (answer.get("ok") is False
                                     or answer.get("error")):
        printer.delete_printer_file(rel)
        printer.delete_printer_file(root_rel)
        raise DirectError(
            "la file MultiACE (Print Hub) a refusé "
            "l'enregistrement (%s) : fichiers retirés, rien en "
            "attente, tu peux réessayer"
            % str(answer.get("error") or "refus")[:200],
            fallback=True, stage="queue")
    return rel, root_rel


# --- .ufp + thumbnail (proven build 35/39 fix) --------------------------
def ufp_thumbnail_png(src):
    try:
        with open(src, "rb") as f:
            head = f.read(1024 * 1024)
    except Exception:
        return None
    best = None
    for m in THUMB_RE.finditer(head):
        w, h, declared = int(m.group(1)), int(m.group(2)), int(m.group(3))
        payload = b"".join(line[2:] for line in m.group(4).splitlines())
        if declared != len(payload):
            continue
        try:
            data = base64.b64decode(payload, validate=True)
        except Exception:
            continue
        if len(data) < 24 or data[:8] != b"\x89PNG\r\n\x1a\n":
            continue
        if (int.from_bytes(data[16:20], "big"),
                int.from_bytes(data[20:24], "big")) != (w, h):
            continue
        if best is None or w * h > best[0]:
            best = (w * h, data)
    return best[1] if best else None


def make_ufp(src, dst, progress=None):
    size = os.path.getsize(src)
    zi = zipfile.ZipInfo(UFP_MODEL, date_time=time.localtime()[:6])
    zi.compress_type = zipfile.ZIP_DEFLATED
    done = 0
    with zipfile.ZipFile(dst, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        thumb = ufp_thumbnail_png(src)
        if thumb:
            ti = zipfile.ZipInfo(UFP_THUMB, date_time=time.localtime()[:6])
            ti.compress_type = zipfile.ZIP_DEFLATED
            zf.writestr(ti, thumb)
        with open(src, "rb") as fi, zf.open(
                zi, "w", force_zip64=size > 0x7FFF0000) as fo:
            while True:
                b = fi.read(1 << 20)
                if not b:
                    break
                fo.write(b)
                done += len(b)
                if progress:
                    progress(done, size)
    return os.path.getsize(dst)


# --- printer Preflight code: static check, then load --------------------
def check_static(core_src):
    try:
        tree = ast.parse(core_src)
    except SyntaxError as e:
        raise DirectError("code de la U1 illisible") from e
    defs = {}
    for node in tree.body:
        if isinstance(node, ast.FunctionDef):
            a = node.args
            defs[node.name] = {x.arg for x in
                               a.posonlyargs + a.args + a.kwonlyargs}
    for fn, params in NEEDS.items():
        if fn not in defs:
            raise DirectError(
                "fonction %s absente : version de multiACE non prise en "
                "charge pour le lancement direct" % fn)
        missing = [p for p in params if p not in defs[fn]]
        if missing:
            raise DirectError(
                "%s a changé (%s) : version de multiACE non prise en "
                "charge pour le lancement direct" % (fn, ", ".join(missing)))
    return {
        "prefs": "prepend_print_prefs" in defs,
        "used": "used_ace_slots_file" in defs,
        "remap": "remap_override" in defs["rewrite_pipeline"],
        "head": {"head_plan", "head_assignment"} <= defs["rewrite_pipeline"],
        "scope": "head_scope" in defs["rewrite_pipeline"],
        "read_prefs": "read_print_prefs" in defs,
    }


def load_printer_code(printer, work_dir):
    src = printer.get_json("/preflight/pysrc", timeout=30, tries=3)
    if not isinstance(src, dict):
        raise DirectError("réponse inattendue de /preflight/pysrc")
    pp_src, core_src = src.get("postprocess"), src.get("core")
    cost_src = src.get("swap_cost")
    for label, text in (("post-processeur", pp_src),
                        ("preflight_core", core_src)):
        if not isinstance(text, str) or not text.strip():
            raise DirectError("%s absent (multiACE trop ancien pour le "
                              "lancement direct)" % label)
    for text in (pp_src, core_src, cost_src or ""):
        if len(text.encode("utf-8")) > MAX_SOURCE:
            raise DirectError("code de la U1 trop gros")
    if ("def match_colors_to_slots" not in pp_src
            or "def build_report" not in core_src):
        raise DirectError("code de la U1 non reconnu")
    caps = check_static(core_src)  # before running anything
    sha = hashlib.sha256(
        (pp_src + "\0" + core_src + "\0" + (cost_src or ""))
        .encode("utf-8")).hexdigest()
    folder = os.path.join(work_dir, "u1code")
    os.makedirs(folder, exist_ok=True)
    files = {"post_process_virtual_toolheads.py": pp_src,
             "preflight_core.py": core_src}
    if isinstance(cost_src, str) and cost_src.strip():
        files["swap_cost.py"] = cost_src
    for fname, text in files.items():
        with open(os.path.join(folder, fname), "w", encoding="utf-8",
                  newline="\n") as f:
            f.write(text)

    def load(name, path):
        spec = importlib.util.spec_from_file_location(name, path)
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        return mod

    old = sys.dont_write_bytecode
    sys.dont_write_bytecode = True
    try:
        pp = load("multiace_u1_postprocess",
                  os.path.join(folder, "post_process_virtual_toolheads.py"))
        core = load("multiace_u1_preflight_core",
                    os.path.join(folder, "preflight_core.py"))
        if "swap_cost.py" in files and hasattr(core, "load_swap_cost"):
            core.load_swap_cost(os.path.join(folder, "swap_cost.py"))
    except DirectError:
        raise
    except Exception as e:
        raise DirectError("le code de la U1 ne se charge pas (%s)" % e) from e
    finally:
        sys.dont_write_bytecode = old
    for fn in NEEDS:
        if not callable(getattr(core, fn, None)):
            raise DirectError("fonction %s absente dans le code de la U1" % fn)
    return pp, core, caps, sha[:10]


# --- assignment formats ---------------------------------------------------
def validate_assignment(job, live):
    """Chosen lanes must exist and be ready in the live state."""
    present = {}
    for s in live.get("live_slots") or []:
        try:
            present[(int(s["ace"]), int(s["slot"]))] = s
        except (KeyError, TypeError, ValueError):
            continue
    for t, lane in enumerate(job["assignment"]):
        if lane.get("kind") == "unused":
            continue  # not used on this plate, index kept
        if lane.get("kind") == "ace":
            key = (int(lane["unit"]), int(lane["slot"]))
            if key not in present:
                raise DirectError(
                    "bobine choisie absente des ACE (filament %d) : "
                    "relance MultiACE Sync" % (t + 1), stage="check")
            if not lane.get("ready"):
                raise DirectError(
                    "bobine vide choisie pour le filament %d" % (t + 1),
                    stage="check")
    return present


def lane_key(lane):
    """Physical spool identity of an assignment entry, or None
    for a filament unused on this plate."""
    if lane.get("kind") == "ace":
        return ("ace", int(lane["unit"]), int(lane["slot"]))
    if lane.get("kind") == "external":
        return ("feeder", int(lane["head"]))
    return None


def collapse_assignment(assignment):
    """Rev13 same spool for several colors.

    Returns (effective, tool_map): the first filament chosen for
    a spool is its representative and keeps the lane; every later
    filament on the same spool becomes "unused" in the effective
    assignment (the proven unused-on-plate shape for the printer
    code) and tool_map sends its tool references to the
    representative. No duplicate = effective is the assignment
    itself and tool_map is empty."""
    reps = {}
    effective = []
    tool_map = {}
    for t, lane in enumerate(assignment):
        key = lane_key(lane)
        if key is None:
            effective.append(lane)
        elif key in reps:
            tool_map[t] = reps[key]
            effective.append({"kind": "unused", "unit": -1,
                              "slot": -1, "head": -1, "ready": False})
        else:
            reps[key] = t
            effective.append(lane)
    return effective, tool_map


_TOOL_SELECT = re.compile(r"^(\s*)T(\d+)(?=$|[\s;])")
_TEMP_CMD = re.compile(r"^\s*M10[49](?=$|[\s;])")
_TOOL_TOKEN = re.compile(r"(?<![A-Za-z0-9_])T(\d+)(?![0-9])")
# Inside M104/M109 the T parameter may touch the S value
# (M109 S210T1): allow a digit before it there, nowhere else.
_TEMP_TOKEN = re.compile(r"(?<![A-Za-z_])T(\d+)(?![0-9])")
_AMS_CMD = re.compile(r"^\s*M62\d(?=$|[\s;])")


def rewrite_tool_references(src_path, dst_path, tool_map):
    """Point the tool references of remapped filaments at their
    new tool (representative filament in Multi/Head, chosen
    feeder head in Normal), in a copy; the sliced original is
    never touched. Only tool-select lines (T<t>) and nozzle
    temperature commands (M104/M109 T<t>, temperature kept) are
    rewritten; comments and thumbnail/metadata stay byte
    identical. Any other reference to a remapped tool refuses
    before upload: a wrong file is never sent. Returns the
    number of rewritten references."""
    rewritten = 0
    with open(src_path, "r", encoding="utf-8", errors="replace",
              newline="") as src, \
            open(dst_path, "w", encoding="utf-8", errors="replace",
                 newline="") as dst:
        for line in src:
            code, sep, comment = line.partition(";")
            stripped = code.strip()
            if stripped and tool_map:
                select = _TOOL_SELECT.match(code)
                if select and int(select.group(2)) in tool_map:
                    code = (select.group(1)
                            + "T%d" % tool_map[int(select.group(2))]
                            + code[select.end():])
                    rewritten += 1
                elif _TEMP_CMD.match(code):
                    def _temp(match):
                        nonlocal rewritten
                        tool = int(match.group(1))
                        if tool in tool_map:
                            rewritten += 1
                            return "T%d" % tool_map[tool]
                        return match.group(0)
                    code = _TEMP_TOKEN.sub(_temp, code)
                elif _AMS_CMD.match(code) or \
                        stripped.startswith("ACE_"):
                    raise DirectError(
                        "référence d'outil non reconnue (%s) avec la "
                        "même bobine pour plusieurs couleurs : rien "
                        "envoyé, passe par la confirmation"
                        % stripped.split()[0], stage="prepare")
                else:
                    for match in _TOOL_TOKEN.finditer(code):
                        if int(match.group(1)) in tool_map:
                            raise DirectError(
                                "référence d'outil non reconnue (%s) "
                                "avec la même bobine pour plusieurs "
                                "couleurs : rien envoyé, passe par "
                                "la confirmation"
                                % stripped.split()[0],
                                stage="prepare")
            dst.write(code + sep + comment)
    return rewritten


def remap_override(job, assignment=None):
    out = {}
    for t, lane in enumerate(
            job["assignment"] if assignment is None else assignment):
        if lane.get("kind") == "unused":
            continue
        if lane.get("kind") != "ace":
            raise DirectError("mode Multi : filament %d hors ACE" % (t + 1))
        synth = int(lane["unit"]) * 4 + int(lane["slot"])
        if synth != t:
            out[str(t)] = synth
    return out


def head_assignment(job, assignment=None):
    out = {}
    for t, lane in enumerate(
            job["assignment"] if assignment is None else assignment):
        if lane.get("kind") == "unused":
            continue
        if lane.get("kind") == "ace":
            out[str(t)] = "slot-%d-%d" % (int(lane["unit"]),
                                          int(lane["slot"]))
        else:
            out[str(t)] = "feeder-%d" % int(lane["head"])
    return out


def read_lines(path, size=1 << 20):
    with open(path, "r", encoding="utf-8", errors="replace",
              newline="") as f:
        rest = ""
        while True:
            block = f.read(size)
            text = rest + block
            if not block:
                if text:
                    yield from text.splitlines(True)
                return
            lines = text.splitlines(True)
            rest = lines.pop() if lines else ""
            yield from lines


def ace_need_scan(path):
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        for line in f:
            c0 = line[:1]
            if c0 == ";":
                if line.startswith(MARKERS):
                    return "mark"
                continue
            if c0 in ("G", "M", "\n", " "):
                continue
            if ACE_NEED.match(line):
                return "ace"
    return "none"


def autoload_heads(path):
    try:
        with open(path, "r", encoding="utf-8", errors="replace") as f:
            head = f.read(1 << 20)
    except Exception:
        return None
    if "; multiACE auto-load:" not in head:
        return None
    heads = sorted({int(m.group(1)) for m in re.finditer(
        r"^ACE_(?:SWAP|LOAD)_HEAD\s+HEAD=([0-3])\b.*?INITIAL=1",
        head, re.MULTILINE)})
    return heads


def prepend_prefs_fallback(in_path, out_path, bed, cam, flow):
    """Old multiACE without prepend_print_prefs: prefs line only.
    Dynamic flow needs the printer code block move, refused upstream."""
    with open(out_path, "w", encoding="utf-8", errors="replace") as out:
        out.write("; multiACE preflight: print preferences\n")
        out.write("SET_PRINT_PREFERENCES BED_LEVEL=%d FLOW_CALIBRATE=%d "
                  "TIME_LAPSE_CAMERA=%d FORCE=1\n"
                  % (1 if bed else 0, 1 if flow else 0, 1 if cam else 0))
        with open(in_path, "r", encoding="utf-8", errors="replace") as src:
            for line in src:
                if line.lstrip().upper().startswith("SET_PRINT_PREFERENCES"):
                    out.write("; multiACE disabled: " + line.lstrip())
                    continue
                out.write(line)


def launch_prefs(core, path):
    reader = getattr(core, "read_print_prefs", None)
    if not callable(reader):
        return None
    with open(path, "rb") as f:
        head = f.read(8192).decode("utf-8", "replace")
    line = reader(head)
    if not isinstance(line, str) or not line.startswith(
            "SET_PRINT_PREFERENCES "):
        return None
    vals = dict(tok.split("=", 1) for tok in line.split()[1:]
                if "=" in tok)
    return {"bed_mesh": vals.get("BED_LEVEL") == "1",
            "camera": vals.get("TIME_LAPSE_CAMERA") == "1",
            "flow_cal": vals.get("FLOW_CALIBRATE") == "1"}


def signature(live):
    return json.dumps([live.get("live_slots"), live.get("head_ctx")],
                      sort_keys=True)


def prepare(printer, job, live):
    """Run the printer code locally; return (final_path, core, caps)."""
    work = job.get("work_dir") or tempfile.mkdtemp(prefix="multiace_direct_")
    os.makedirs(work, exist_ok=True)
    if _PROGRESS:
        _PROGRESS.check_cancel()
    pp, core, caps, _sha = load_printer_code(printer, work)
    if _PROGRESS:
        _PROGRESS.check_cancel()
    mode = job["mode"]
    # Rev13: collapse same-spool filaments onto their
    # representative before the printer code sees anything (see
    # header). No duplicate = original file and assignment,
    # exactly the validated path.
    effective, tool_map = collapse_assignment(job["assignment"])
    extra = {}
    if mode == "multi":
        if not caps["remap"]:
            raise DirectError(
                "cette version de multiACE ne permet pas d'imposer une "
                "bobine en lancement direct")
        extra["remap_override"] = remap_override(job, effective)
        plan = "slicer"
    elif mode == "head":
        if not caps["head"]:
            raise DirectError(
                "cette version de multiACE ne permet pas le mode Head "
                "en lancement direct")
        extra["head_plan"] = "loadout"
        extra["head_assignment"] = head_assignment(job, effective)
        plan = "head"
    else:
        raise DirectError("mode inconnu : %s" % mode)
    tmp_a, tmp_b, tmp_c = (os.path.join(work, n)
                           for n in ("a.gcode", "b.gcode", "c.gcode"))
    path = job["gcode_path"]
    if tool_map:
        collapsed = os.path.join(work, "meme-bobine.gcode")
        rewrite_tool_references(path, collapsed, tool_map)
        if os.path.getsize(collapsed) < 1024:
            raise DirectError("fichier préparé vide, rien envoyé")
        path = collapsed
        if _PROGRESS:
            _PROGRESS.check_cancel()
    colors, types, naces, _used, _plan, meta = core.parse_meta(
        pp, read_lines(path))
    final = core.rewrite_pipeline(
        pp, src_path=path, tmp_a=tmp_a, tmp_b=tmp_b,
        slicer_colors=colors, slicer_types=types, num_aces=naces,
        live_slots=live["live_slots"],
        head_ctx=live.get("head_ctx") or {"mode": "multi"},
        mode=plan, meta=meta, **extra)
    opts = job.get("options") or {}
    bed = bool(opts.get("bed_leveling"))
    cam = bool(opts.get("timelapse"))
    flow = bool(opts.get("dynamic_flow"))
    # Rev11 send_only: always write the explicit prefs line (zeros
    # included), so the options chosen here are the ones in the
    # waiting file whenever it is launched later, never whatever
    # prefs the printer happens to hold then.
    if bed or cam or flow or job.get("send_only") is True:
        other = next(p for p in (tmp_a, tmp_b, tmp_c)
                     if p != final and p != path)
        if caps["prefs"]:
            core.prepend_print_prefs(final, other, bed, cam, flow)
        elif flow:
            raise DirectError(
                "Dynamic flow demande le code récent de la U1 : "
                "lancement direct refusé, passe par la confirmation")
        else:
            prepend_prefs_fallback(final, other, bed, cam, flow)
        final = other
    # Verify the prepared file before any upload.
    if not os.path.exists(final) or os.path.getsize(final) < 1024:
        raise DirectError("fichier préparé vide, rien envoyé")
    if ace_need_scan(final) == "ace":
        raise DirectError(
            "le fichier préparé n'a pas la marque multiACE alors qu'il "
            "utilise les ACE : envoi annulé")
    if caps["used"] and hasattr(core, "used_ace_slots_file"):
        present = {(s.get("ace"), s.get("slot"))
                   for s in live["live_slots"]}
        used = {tuple(x) for x in core.used_ace_slots_file(final) or []}
        if not used <= present:
            raise DirectError(
                "le fichier utilise une bobine absente : envoi annulé")
    return final, core, caps


def run(job):
    global _PROGRESS
    progress = Progress(job)
    _PROGRESS = progress
    host = host_allowed(job.get("host"))
    if not host:
        raise DirectError("adresse refusée : réseau local ou Tailscale "
                          "seulement, rien envoyé", stage="check")
    if not os.path.exists(job.get("gcode_path") or ""):
        raise DirectError("fichier découpé introuvable", stage="check")
    send_only = job.get("send_only") is True
    printer = Printer(host)
    progress.check_cancel()
    progress.write("spools", force=True)
    # Rev11: a waiting send never starts anything, so a busy printer
    # is not a refusal (next file while one prints). Direct launch
    # keeps the validated busy refusal.
    mode = job.get("mode")
    if not send_only:
        printer.check_free(mode)
    progress.check_cancel()
    opts = job.get("options") or {}
    if mode == "normal":
        # No ACE: identity feeder assignment = validated path, file
        # sent as sliced, options through the prefs endpoint,
        # refusal = no launch. Rev13: the same feeder spool may
        # serve several filaments (chosen head may differ from the
        # filament index); the tool references of a prepared copy
        # then point at the chosen head, original untouched.
        tool_map = {}
        for t, lane in enumerate(job["assignment"]):
            if lane.get("kind") == "unused":
                continue
            if lane.get("kind") != "external" or \
                    not 0 <= int(lane["head"]) < 4:
                raise DirectError(
                    "sans ACE, chaque filament doit être sur une "
                    "tête feeder (T1 à T4) : passe par la "
                    "confirmation",
                    stage="check")
            if int(lane["head"]) != t:
                tool_map[t] = int(lane["head"])
        send_path = job["gcode_path"]
        if tool_map or send_only:
            progress.write("prepare", force=True)
            work = job.get("work_dir") or tempfile.mkdtemp(
                prefix="multiace_direct_")
            os.makedirs(work, exist_ok=True)
            if tool_map:
                remapped = os.path.join(work, "meme-bobine.gcode")
                rewrite_tool_references(
                    job["gcode_path"], remapped, tool_map)
                if os.path.getsize(remapped) < 1024:
                    raise DirectError(
                        "fichier préparé vide, rien envoyé")
                send_path = remapped
                progress.check_cancel()
            if send_only:
                # Options live in the waiting file (explicit prefs
                # line, zeros included); no prefs POST, the current
                # printer state is not touched. Original sliced
                # file unchanged.
                waiting = os.path.join(work, "attente.gcode")
                prepend_prefs_fallback(
                    send_path, waiting,
                    bool(opts.get("bed_leveling")),
                    bool(opts.get("timelapse")),
                    bool(opts.get("dynamic_flow")))
                if os.path.getsize(waiting) < 1024:
                    raise DirectError(
                        "fichier préparé vide, rien envoyé")
                send_path = waiting
                progress.check_cancel()
        if not send_only and any(opts.values()):
            progress.write("prefs", force=True)
            try:
                printer.post_json("/preflight/prefs", {
                    "bed_mesh": bool(opts.get("bed_leveling")),
                    "camera": bool(opts.get("timelapse")),
                    "flow_cal": bool(opts.get("dynamic_flow"))},
                    timeout=60)
            except DirectError as e:
                if not service_absent(e):
                    raise
                # Rev48 standard sans ACE: no prefs endpoint on
                # this U1, options go in a copy as the same
                # SET_PRINT_PREFERENCES line the waiting send
                # writes. Original sliced file untouched.
                work = job.get("work_dir") or tempfile.mkdtemp(
                    prefix="multiace_direct_")
                os.makedirs(work, exist_ok=True)
                with_prefs = os.path.join(work, "options.gcode")
                prepend_prefs_fallback(
                    send_path, with_prefs,
                    bool(opts.get("bed_leveling")),
                    bool(opts.get("timelapse")),
                    bool(opts.get("dynamic_flow")))
                if os.path.getsize(with_prefs) < 1024:
                    raise DirectError(
                        "fichier préparé vide, rien envoyé")
                send_path = with_prefs
                progress.check_cancel()
        # Last safe cancel point: after this the upload is never
        # interrupted, so its outcome can never be made unknown.
        progress.check_cancel()
        progress.write("upload", 0, -1, force=True)
        queue_path = ""
        printer_path = ""
        if send_only:
            # Rev18: Print Hub queue + printer files, same name.
            queue_path, printer_path = enqueue_waiting(
                printer, send_path, job["name"], mode,
                used_slots_for(None, send_path, job["assignment"]),
                progress.upload_bytes)
            progress.write("waiting", force=True)
        else:
            resp = printer.upload_start(send_path, job["name"],
                                        progress.upload_bytes,
                                        start_print=True)
            progress.write("starting", force=True)
            verify_upload(resp, False)
        progress.write("done", force=True)
        return {"ok": True, "stage": "done",
                "print_started": not send_only,
                "send_only": send_only, "waiting": send_only,
                "queued": send_only, "queue_path": queue_path,
                "printer_path": printer_path,
                "autoload": []}
    live = printer.livedata()
    validate_assignment(job, live)
    progress.check_cancel()
    sig = signature(live)
    progress.write("prepare", force=True)
    final, core, _caps = prepare(printer, job, live)
    progress.check_cancel()
    # Spools must not have changed during preparation.
    live2 = printer.livedata()
    if signature(live2) != sig:
        raise DirectError(
            "les bobines ont changé pendant la préparation : rien "
            "%s, vérifie l'attribution"
            % ("envoyé" if send_only else "lancé"), stage="check")
    if not send_only:
        printer.check_free()
    prefs = launch_prefs(core, final)
    # Rev11: no prefs POST for a waiting send (current printer state
    # untouched); the explicit prefs line is already in the file.
    if not send_only and prefs and any(prefs.values()):
        progress.check_cancel()
        progress.write("prefs", force=True)
        try:
            printer.post_json("/preflight/prefs", prefs, timeout=60)
        except DirectError as e:
            raise DirectError(
                "options refusées par la U1 : impression non lancée (%s)"
                % e, stage="prefs") from e
    # Last safe cancel point (see Normal mode above).
    progress.check_cancel()
    progress.write("upload", 0, -1, force=True)
    queue_path = ""
    printer_path = ""
    if send_only:
        # Rev18: Print Hub queue + printer files, same name; the
        # prepared file keeps assignment, options and thumbnail.
        queue_path, printer_path = enqueue_waiting(
            printer, final, job["name"], mode,
            used_slots_for(core, final, job["assignment"]),
            progress.upload_bytes)
        progress.write("waiting", force=True)
    else:
        resp = printer.upload_start(final, job["name"],
                                    progress.upload_bytes,
                                    start_print=True)
        progress.write("starting", force=True)
        verify_upload(resp, False)
    progress.write("done", force=True)
    return {"ok": True, "stage": "done",
            "print_started": not send_only,
            "send_only": send_only, "waiting": send_only,
            "queued": send_only, "queue_path": queue_path,
                "printer_path": printer_path,
            "autoload": autoload_heads(final)}


def main(argv):
    if len(argv) != 3:
        print("usage: multiace_direct_prepare.py <job.json> <result.json>",
              file=sys.stderr)
        return 3
    job_path, result_path = argv[1], argv[2]
    result = {"ok": False, "stage": "check", "error": "",
              "fallback_inbox": True, "print_started": False,
              "send_only": False, "waiting": False,
              "queued": False, "queue_path": "", "printer_path": "",
              "autoload": None}
    code = 2
    try:
        with open(job_path, "r", encoding="utf-8") as f:
            job = json.load(f)
        result["send_only"] = job.get("send_only") is True
        result.update(run(job))
        result["fallback_inbox"] = False
        code = 0
    except DirectError as e:
        result.update(error=str(e), stage=e.stage,
                      fallback_inbox=e.fallback)
        code = 2 if e.fallback else 3
        if _PROGRESS:
            _PROGRESS.write(
                "cancelled" if e.stage == "cancelled" else "failed",
                force=True)
    except Exception as e:  # never crash without a result file
        result.update(error="échec du lancement direct (%s)" % e,
                      stage="prepare", fallback_inbox=True)
        code = 2
        if _PROGRESS:
            _PROGRESS.write("failed", force=True)
    try:
        with open(result_path, "w", encoding="utf-8") as f:
            json.dump(result, f, ensure_ascii=False)
    except Exception:
        pass
    print("RESULT " + json.dumps(result, ensure_ascii=False), flush=True)
    return code


if __name__ == "__main__":
    sys.exit(main(sys.argv))
