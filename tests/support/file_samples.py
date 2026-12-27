"""A home folder with the files that the prototype begins with, in design/orla-core.js, for tests. Only in a new folder.

Usage: file_samples.py HOME CONFIG DATA
"""

import os
from pathlib import Path
import pwd
import shutil
import sys
import urllib.parse

ROOT = Path(__file__).resolve().parents[2]
FOLDERS = {"DESKTOP": "Área de trabalho", "DOCUMENTS": "Documentos", "DOWNLOAD": "Downloads", "PICTURES": "Imagens",
           "VIDEOS": "Vídeos", "MUSIC": "Música"}
WALLPAPERS = {"orla": "Orla", "dunas": "Dunas", "salinas": "Salinas", "corrente": "Corrente", "serra": "Serra"}
TEXTS = {
    "Área de trabalho/Comece aqui.txt": "Boas-vindas ao Orla\n",
    "Área de trabalho/Projetos/Ideias.txt": "Ideias soltas\n\n– Um papel de parede para cada estação\n",
    "Documentos/Atalhos de teclado.txt": "Atalhos do Orla\n\nCtrl + K        Menu de aplicativos\n",
    "Documentos/Lista de compras.txt": "Café em grãos\nLimão\nPão de fermentação natural\nPilhas AA",
    "Documentos/Viagem/O que levar.txt": "Protetor solar\nCarregador\nChapéu\nLivro\nGarrafa de água",
    "Downloads/Guia do Terminal.txt": "Comandos do Terminal do Orla\n",
}
TRASHED = ("Rascunho antigo.txt", "Um rascunho que já não serve.")


def fill(home, config=None):
    """In a folder of the test, which has to be empty of these. "config" is where its programs keep their settings."""
    home = Path(home)
    # The one of the account, whatever the test says that it is.
    if home == Path(pwd.getpwuid(os.getuid()).pw_dir):
        raise ValueError("Never in the home of the person")
    config = Path(config or home / ".config")
    config.mkdir(parents=True, exist_ok=True)
    (config / "user-dirs.dirs").write_text("".join(f'XDG_{name}_DIR="{home / folder}"\n' for name, folder in FOLDERS.items()))
    for folder in (*FOLDERS.values(), "Área de trabalho/Projetos/Referências"):
        (home / folder).mkdir(parents=True, exist_ok=True)
    for name, text in TEXTS.items():
        path = home / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)
    for wallpaper, title in WALLPAPERS.items():
        for letter, when in (("l", "de dia"), ("d", "à noite")):
            shutil.copy(ROOT / f"design/img/{wallpaper}-{letter}.jpg", home / f"Imagens/{title} {when}.jpg")
    for name in ("Maré Baixa.ogg", "Farol.ogg", "Vento Sul.ogg", "Sal e Sol.ogg"):
        (home / "Música" / name).write_bytes(b"OggS" + bytes(2000))
    for name in ("Maré Alta.webm", "Travessia Noturna.webm"):
        (home / "Vídeos" / name).write_bytes(bytes(2000))


def trash(data, home, name=TRASHED[0], text=TRASHED[1]):
    """As the specification of freedesktop has it, in the data directory of the test."""
    place = Path(data) / "Trash"
    for folder in ("files", "info"):
        (place / folder).mkdir(parents=True, exist_ok=True)
    (place / "files" / name).write_text(text)
    origin = urllib.parse.quote(os.path.join(home, "Documentos", name))
    (place / "info" / f"{name}.trashinfo").write_text(f"[Trash Info]\nPath={origin}\nDeletionDate=2026-12-20T10:00:00\n")


if __name__ == "__main__":
    fill(sys.argv[1], sys.argv[2])
    trash(sys.argv[3], sys.argv[1])
