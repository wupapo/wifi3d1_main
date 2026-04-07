import socket, json, time, threading
from typing import Iterator, Dict, Any, Optional, Tuple, List
import numpy as np
from loguru import logger

def _parse_esp32_json(pkt: bytes) -> Optional[np.ndarray]:
    """Parse ESP32-CSI UDP JSON.
       Supports two formats:
       1. ESP32-CSI-Tool: {"type":"CSI_DATA", "csi":[...]}
       2. wifi_csi_sender.ino: {"ts":..., "rssi":..., "ch":..., "pkt":..., "amp":[...]}
       Returns complex CSI array shape (Nsub,) as complex64."""
    try:
        obj = json.loads(pkt.decode('utf-8', errors='ignore'))
        if not isinstance(obj, dict):
            return None

        # Try to find CSI data under any known key
        csi = (obj.get('csi') or obj.get('csi_data') or obj.get('data')
               or obj.get('amp') or obj.get('amp_fused'))

        if csi is None:
            return None

        csi = np.asarray(csi, dtype=np.int16)
        # ESP32 typically interleaves I/Q; convert if even-length
        if csi.ndim == 1 and (csi.size % 2) == 0 and csi.size > 2:
            iq = csi.astype(np.float32).reshape(-1, 2)
            comp = iq[:, 0] + 1j * iq[:, 1]
            return comp.astype(np.complex64)
        # Already complex or single-valued amplitudes
        if np.iscomplexobj(csi):
            return csi.astype(np.complex64)
        return csi.astype(np.complex64)
    except Exception:
        return None

class ESP32UDPCSISource:
    """Listen for ESP32-CSI on UDP and yield (ts, csi_vector)."""
    def __init__(self, port: int = 5566, mtu: int = 2000, bind: str = "0.0.0.0"):
        self.port = port
        self.mtu = mtu
        self.bind = bind
        self._sock = None
        self._stop = threading.Event()

    def start(self):
        self._sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self._sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self._sock.bind((self.bind, self.port))
        logger.info(f"[ESP32] UDP listening on {self.bind}:{self.port}")

    def stop(self):
        self._stop.set()
        if self._sock:
            try: self._sock.close()
            except: pass

    def frames(self) -> Iterator[Tuple[float, np.ndarray]]:
        if self._sock is None: self.start()
        while not self._stop.is_set():
            try:
                data, _ = self._sock.recvfrom(self.mtu)
                arr = _parse_esp32_json(data)
                if arr is None: continue
                yield (time.time(), arr)
            except OSError as e:
                import errno
                if e.errno == errno.EBADF:
                    break  # Socket closed during auto-recovery
                else:
                    logger.warning(f"UDP Recv Error: {e}")
            except Exception as e:
                logger.warning(f"Unexpected UDP Error: {e}")
