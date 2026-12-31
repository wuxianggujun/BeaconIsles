"""Local release signing. Never place private material in the project, logs, command line or APK."""
import ctypes as ct
from ctypes import wintypes as wt
import os
from pathlib import Path
import secrets
import subprocess

HOME = Path(os.environ['LOCALAPPDATA']) / 'BeaconIslesSigning'
STORE = HOME / 'BeaconIsles.p12'
WRAPPED = HOME / 'passphrase.dpapi'
JAVA = Path(os.environ.get('JAVA_HOME', 'D:/Programs/Java/jdk-17')) / 'bin'
ALIAS = 'beaconisles'
ENV = 'BEACONISLES_STORE_PASSWORD'


class Blob(ct.Structure):
    _fields_ = [('size', wt.DWORD), ('data', ct.c_void_p)]


def protect(raw, decrypt=False):
    buf = ct.create_string_buffer(raw)
    source, dest = Blob(len(raw), ct.addressof(buf)), Blob()
    lib = ct.WinDLL('crypt32', use_last_error=True)
    fn = lib.CryptUnprotectData if decrypt else lib.CryptProtectData
    if not fn(ct.byref(source), None, None, None, None, 1, ct.byref(dest)):
        raise ct.WinError(ct.get_last_error())
    try:
        return ct.string_at(dest.data, dest.size)
    finally:
        ct.memset(dest.data, 0, dest.size)
        ct.windll.kernel32.LocalFree(ct.c_void_p(dest.data))


def credentials(create=False):
    if not STORE.exists() and not WRAPPED.exists() and create:
        # An existing signing directory with missing files is not a new signing identity.
        HOME.mkdir(exist_ok=False)
        secret = secrets.token_hex(32).encode('ascii')
        with WRAPPED.open('xb') as stream:
            stream.write(protect(secret))
        subprocess.run([JAVA/'keytool.exe', '-genkeypair', '-noprompt', '-storetype', 'PKCS12',
                        '-keystore', STORE, '-alias', ALIAS, '-storepass:env', ENV, '-keyalg', 'RSA',
                        '-keysize', '3072', '-validity', '12000', '-dname', 'CN=Beacon Isles Release'],
                       env={**os.environ, ENV: secret.decode('ascii')}, check=True, stdin=subprocess.DEVNULL)
    if not STORE.is_file() or not WRAPPED.is_file():
        raise RuntimeError('Restore the original signing identity before publishing an update')
    return {**os.environ, ENV: protect(WRAPPED.read_bytes(), decrypt=True).decode('ascii')}


def sign(build_tools, aligned, signed):
    pin = Path(__file__).resolve().parents[1] / 'android/release-cert.sha256'
    if pin.exists() and not STORE.is_file():
        raise RuntimeError('Existing release certificate. Restore the original private key to sign an update.')
    subprocess.run([JAVA/'java.exe', '-jar', build_tools/'lib/apksigner.jar', 'sign',
                    '--ks', STORE, '--ks-key-alias', ALIAS, '--ks-pass', 'env:'+ENV,
                    '--v1-signing-enabled', 'false', '--v2-signing-enabled', 'true',
                    '--v3-signing-enabled', 'true', '--v4-signing-enabled', 'false',
                    '--out', signed, aligned], env=credentials(create=True), check=True, stdin=subprocess.DEVNULL)


if __name__ == '__main__':
    # Optional offline owner backup. Only the destination password is entered interactively in keytool.
    import sys
    if len(sys.argv)!=2:
        raise SystemExit('Supply a new .p12 backup path on a private offline drive')
    dest = Path(sys.argv[1]).resolve()
    if dest.exists() or dest.suffix.lower()!='.p12' or dest.is_relative_to(Path(__file__).resolve().parents[1]):
        raise SystemExit('Choose a new .p12 outside the game repository')
    subprocess.run([JAVA/'keytool.exe', '-importkeystore', '-srckeystore', STORE,
                    '-srcstorepass:env', ENV, '-destkeystore', dest, '-deststoretype', 'PKCS12'],
                   env=credentials(), check=True)
