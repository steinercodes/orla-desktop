# Recursos e licenças

O Orla é distribuído sob a **GPL-3.0 ou posterior**, escolhida pelo proprietário em 2026-12-26 ([ADR 0020](adr/0020-license-and-channel.md)). O texto está em [LICENSE](../LICENSE). As exceções, com licença própria, são as duas fontes e o arquivo de protocolo do KDE da tabela abaixo.

O design original e o material fornecido foram preservados.

## Origem das imagens

O proprietário declarou em 2026-12-26 que os papéis de parede, os ícones e o logotipo foram **gerados por IA, com o Claude Code**, para este projeto. São distribuídos com a mesma licença do Orla.

- **Conferência dos símbolos**, no mesmo dia: os 229 desenhos do Orla foram comparados, traço por traço, com 25.998 arquivos do Lucide, Feather, Tabler, Heroicons e Phosphor. Só três coincidem inteiros, e são formas elementares: o sinal de menos, o de mais e dois círculos concêntricos. Isso não prova que não se pareçam com outros desenhos. O símbolo da Ajuda, desenhado com o Claude Code em 2026-12-27, é posterior e não passou por essa comparação.
- **Alcance da licença:** em vários países, o que uma IA gera pode não ter proteção de direito autoral. Isso não impede o Orla de distribuir as imagens, mas pode impedir que se exija algo de quem as copie. Não é um parecer jurídico.

## Recursos e dependências

| Recurso | Estado |
|---|---|
| Onest e JetBrains Mono em `design/fontes` | Arquivos WOFF2 e documentos de licença presentes em design/fontes; conservar os textos. São do protótipo e não entram no produto, que usa as duas fontes abaixo. Os textos de licença são instalados em `share/licenses/orla-desktop`. |
| `qml/Orla/fonts/Onest.ttf` | Onest 2.001, do repositório do Google Fonts, sem alterações. SIL OFL 1.1, sem nome reservado; texto em `Onest-OFL.txt`. SHA-256 `966c5c29b4755da84b6854d5c21dd4eaa2420225d0e9874de602de176d4a9f31`. Larguras iguais às do arquivo web do protótipo (SPEC 0011). |
| `qml/Orla/fonts/JetBrainsMono.ttf` | JetBrains Mono 2.211, da mesma origem, sem alterações. SIL OFL 1.1, sem nome reservado; texto em `JetBrainsMono-OFL.txt`. SHA-256 `48715a42ec242c21e9f02692891e147d022299a52e48d5e413e1a942193ffeda`. |
| `qml/Orla/icons/` | Derivados de `design/img` por `tools/derive_icons.py`, só com construções equivalentes que o Qt entende. Mesma procedência e mesma licença dos originais. |
| KConfig Core 6.33 (KDE) | Biblioteca do sistema, usada por ligação dinâmica para guardar as preferências. LGPL. |
| KCoreAddons, KIO, KService e KWindowSystem 6.33 (KDE) | Bibliotecas do sistema, por ligação dinâmica: descobrir aplicativos, interpretar `Exec`, foco de janelas novas, desfoque e, em Arquivos, listar, copiar e a lixeira. LGPL-2.0 ou LGPL-3.0. Do KIO, só as partes sem telas. |
| KWayland e libkscreen 6.8 (KDE) | Bibliotecas do sistema, por ligação dinâmica: janelas, áreas de trabalho e monitor principal. LGPL-2.0 ou posterior. |
| KGlobalAccel 6.33 (KDE) | Biblioteca do sistema, por ligação dinâmica: atalhos globais. LGPL-2.0 ou LGPL-3.0. Traz junto a Qt Widgets, sem uso visível. |
| NVML, `libnvidia-ml.so.1` (NVIDIA) | Biblioteca do driver, aberta durante o uso e só quando há uma placa NVIDIA: uso e temperatura dela. Proprietária; não é distribuída com o Orla, nem é dependência dele. O Orla funciona igual sem ela, só sem esses dois números. |
| KDBusAddons e KGuiAddons 6.33 (KDE) | Bibliotecas do sistema, por ligação dinâmica: uma só janela por aplicativo; gravação de teclas, pedido de foco e área de transferência. LGPL-2.0 ou LGPL-3.0. |
| libpulse 17 e libpipewire 1.6 | Bibliotecas do sistema, por ligação dinâmica: som (`src/services`) e o filtro do equalizador (`src/sound-filter`). LGPL-2.1 ou posterior e MIT. |
| libsystemd 262 | Biblioteca do sistema, por ligação dinâmica: levar ao registro do sistema o que a sessão diz (`src/session/start.cpp`). LGPL-2.1 ou posterior. |
| KIdleTime 6.33 (KDE) | Biblioteca do sistema, por ligação dinâmica: apagar a tela sem uso. LGPL-2.0 ou LGPL-3.0. |
| polkit-qt6 0.201 (KDE), com `polkit-gobject` | Bibliotecas do sistema, por ligação dinâmica: a conversa sobre a senha nas permissões. LGPL-2.0 ou posterior; o pacote também lista BSD-3-Clause e GPL-2.0 ou posterior. Todas são compatíveis com a GPL-3.0. |
| libxcrypt 4.5 | Biblioteca do sistema, por ligação dinâmica: embaralhar a senha de uma conta nova (`src/services/password_hash`). LGPL-2.1 ou posterior; o pacote diz só "LGPL". Compatível com a GPL-3.0. |
| GNU MPFR 4.2, com a GMP | Bibliotecas do sistema, por ligação dinâmica: as contas da Calculadora (`apps/calculator/real`). LGPL-3.0 ou posterior; a GMP também pode ser usada como GPL-2.0. |
| ICU 78 | Biblioteca do sistema, da qual o Qt já depende, por ligação dinâmica: os nomes das cidades e dos países do Relógio (`apps/clock/city_names`). Unicode-3.0. |
| libical 4.0 | Biblioteca do sistema, por ligação dinâmica: ler e escrever os eventos (`src/calendar/event_file`). LGPL-2.1 ou MPL-2.0, à escolha. |
| `kimageformats` 6.33 (KDE) | Plugins do sistema que o Qt carrega: imagens AVIF, HEIF e JPEG XL na Galeria e nas miniaturas. LGPL-2.0 ou LGPL-3.0. Sem eles, só esses formatos deixam de abrir. |
| Qt Multimedia 6.12, com o plugin do FFmpeg | Biblioteca do sistema, por ligação dinâmica: tocar música e vídeo (`apps/player`). LGPL-3.0 ou GPL-3.0. O plugin carrega a FFmpeg do sistema, que neste computador (n9.1) é distribuída como GPL-3.0 ou posterior: compatível com a licença do Orla. |
| TagLib 2.3 | Biblioteca do sistema, por ligação dinâmica: título, autor e duração das músicas (`apps/player/track`). LGPL-2.1 ou MPL-1.1, à escolha. |
| AccountsService, `shadow` e greetd | Programas do sistema, chamados por D-Bus, por entrada e saída ou por soquete. Nada deles entra no Orla. |
| KDecoration3 6.8 (KDE) | Biblioteca do sistema, por ligação dinâmica: a moldura (`src/decoration`), que o KWin carrega. LGPL-2.1 ou LGPL-3.0. |
| Cabeçalhos do KWin 6.8 (KDE) | Só na construção do efeito dos cantos (`src/corners`). GPL-2.0 ou posterior: compatível com a licença do Orla. |
| libxkbcommon 1.13 | Biblioteca do sistema, por ligação dinâmica: símbolos do teclado em uso. MIT. |
| LayerShellQt 6.8 (KDE) | Biblioteca do sistema, por ligação dinâmica: posição da barra, da doca e dos menus. Os cabeçalhos declaram LGPL-2.1 ou LGPL-3.0; o pacote também lista GPL-2.0 ou posterior. Compatíveis com a GPL-3.0. |
| DejaVu 2.37 (`ttf-dejavu`) | Fonte do sistema, pedida pelo pacote: tem os sinais √, π, ʸ e ⌫ da Calculadora, que a Onest não tem. Licença própria, permissiva (Bitstream Vera). |
| Qt Shader Tools 6.12 | Só na construção: compila `qml/Orla/shaders/outer_shadow.frag`, código próprio. O programa `qsb` é GPL-3.0 com exceção para o resultado. |
| `ext-background-effect-v1.xml` | Do pacote `wayland-protocols`, lido durante a construção. MIT. |
| 10 papéis de parede originais | Gerados por IA para o projeto, conforme a declaração acima. GPL-3.0 ou posterior. |
| Ícones SVG e logotipo | Gerados por IA para o projeto, conforme a declaração acima. GPL-3.0 ou posterior. |
| `design/support.js` | **Não distribuir.** Traz o React, que é MIT, e o motor da ferramenta em que o protótipo foi feito, sem licença declarada. Fica fora do pacote e dos arquivos de código-fonte (`.gitattributes`), e tem de ficar fora do repositório público. |
| Restante do protótipo (`design/*.html`, `*.css`, `*.js`) e capturas em `referencias/` | Referência de comportamento. Também fora do pacote e dos arquivos de código-fonte, porque nada disso é necessário para montar o Orla. |
| Dependências nativas | Registrar licença, versão, finalidade e obrigações de redistribuição de cada componente direto e empacotado. |
| `src/portal/protocols/zkde-screencast-unstable-v1.xml` | Cópia sem alterações do projeto `plasma-wayland-protocols` 1.22.0, do KDE. LGPL-2.1-or-later, declarada no próprio arquivo e no pacote. Usada na construção do `orla-portal` (ADR 0003). Trocar pelo pacote do sistema quando ele estiver instalado. |
| Navegador/terminal externos | Respeitar licenças e marcas; dock usa os ícones genéricos do Orla, atribuição e nomes reais quando necessário. |

Antes da publicação, manter inventário de recursos e dependências, arquivos de avisos, licenças exigidas e origem das fontes. Não atribuir autoria ou permissão sem evidência. Se um recurso não tiver direitos confirmados, propor substituto fiel e pedir autorização antes de alterar o design.
