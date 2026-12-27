# Matriz de compatibilidade

Situação em 2026-12-24. "Testado" quer dizer que os testes do projeto passaram com essa versão, neste computador. Nada aqui promete estabilidade em outro.

## Sistema

| Parte | Mínimo exigido | Testado | Observação |
|---|---|---|---|
| Distribuição | Arch Linux ou derivada, x86_64 | CachyOS, kernel 7.3.9 | |
| KWin | 6.8 | 6.8.4 (pacotes `-2.1` e `-3.1`) | Cantos, visão geral e moldura só valem para a versão da construção (ADRs 0002, 0009 e 0019) |
| KDecoration3, KWayland, libkscreen, LayerShellQt, kscreenlocker | 6.8 | 6.8.4 | |
| Qt | 6.11 | 6.12.1 | O código do Orla não usa API privada, mas o que o Qt gera a partir do QML usa; o gancho do pacote confere os símbolos quando o Qt é atualizado |
| KDE Frameworks | 6.33 | 6.33.0 | |
| ICU, libical, TagLib, MPFR | os da construção | 78.3, 4.0.9, 2.3.2, 4.2.2 | Número novo pede nova construção; o gancho do pacote avisa |
| Compilador | C++23 | GCC 16.2.1; análise com Clang 23.1.7 | |

Um ensaio com o systemd 263, a Mesa 26.3.3 e a GLib 2.90.3 abriu a sessão normalmente (SPEC 0035).

## Vídeo e telas

| Parte | Testado | Pendente |
|---|---|---|
| Placa | NVIDIA RTX 4060 Ti, driver 620.85.02 | AMD, Intel e sem aceleração |
| Tipo de sessão | KWin aninhado em janela e virtual | Sessão direta no hardware (DRM/KMS) |
| Tamanhos | 1280 × 800, 1440 × 900, 1920 × 1080, 2560 × 1080, 2560 × 1440, 2880 × 1800 e 3840 × 2160 | |
| Escalas | 100, 125, 150 e 200% | |
| Monitores | De um a três, que chegam, saem e mudam de escala | Monitores reais: brilho, luz noturna, resolução, frequência e rotação |

## Serviços

| Serviço | Com o serviço real | Com um serviço inventado |
|---|---|---|
| Som (PipeWire) | Um PipeWire próprio dos testes, sem aparelho | Todos os fluxos |
| Rede e Wi-Fi (NetworkManager 1.58), Bluetooth (BlueZ 5.88) | Na máquina virtual, com rádios simulados | Todos os fluxos |
| Energia (UPower, power-profiles-daemon, logind) | Na máquina virtual: suspender, reiniciar, desligar e bateria simulada | Todos os fluxos |
| Discos (UDisks 2.12) | Na máquina virtual, com pendrives FAT e NTFS | Todos os fluxos |
| Permissões (polkit 128) e contas (AccountsService) | Na máquina virtual | Todos os fluxos |
| Bloqueio (kscreenlocker 6.8.4) | Na máquina virtual, com a senha do sistema | A tela do produto |
| Entrada (GDM 51 e greetd) | Na máquina virtual, com a volta ao GDM | Todos os fluxos do greetd |
| Portais (xdg-desktop-portal 1.22.2) | Sim, em barramento próprio | |

## Aplicativos de fora

| Tipo | Testado | Pendente |
|---|---|---|
| Wayland e XWayland | Alacritty, GTK 4 com libadwaita, Qt 6 e clientes de teste | |
| Isolados | `bwrap` com a identificação do Flatpak, e um Flatpak instalado na máquina virtual | |
| Navegador | Firefox, em roteiro à parte e na máquina virtual | |
| Leitor de tela | A árvore de acessibilidade, lida pelos testes. Orca em uso nas Configurações, no menu, no painel rápido e nas Notas | Orca nos outros aplicativos |

Os serviços reais só são usados na máquina virtual (SPEC 0037). O Orla, ao abrir, se oferece a eles para responder por senhas, pareamentos e pelo botão de energia. Neste computador, isso disputaria o lugar da sessão em uso.

Ao mudar de versão, rode `tools/check.sh` e `tests/vm/test_vm.py`, e atualize as duas primeiras tabelas.
