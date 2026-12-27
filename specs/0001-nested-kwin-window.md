# SPEC 0001 — Janela KWin aninhada vazia

- Estado: validada pelo proprietário em 2026-12-22
- Responsável e data: Claude Code, com aprovação do proprietário; 2026-12-22
- Etapa do roteiro: Etapa 1, primeira prova prática (inclui o fechamento do inventário da Etapa 0)
- ADRs relacionados: nenhum

## Problema e objetivo

Provar que o KWin instalado, sem modificações, abre como janela dentro da sessão GNOME/Wayland em uso, sem substituí-la nem alterar sua configuração. Todas as provas seguintes dependem disso.

## Escopo e fora de escopo

- No escopo: abrir, observar, encerrar e reabrir uma janela vazia de 1440 × 900 com `tools/run-nested.sh`.
- Fora do escopo: cliente Qt, superfícies do Orla, XWayland, decoração, efeitos, vidro, instalação de pacotes, login e bloqueio.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Janela vazia visível em 1440 × 900 | Confirmação visual do proprietário; saída `wl_output` de 1440 × 900 | Verificado; o proprietário viu a janela vazia, com fundo preto |
| R2 | Socket próprio `orla-dev-*`, conectado ao `wayland-0` anfitrião | Socket em `XDG_RUNTIME_DIR` e consulta dos protocolos | Verificado |
| R3 | Renderização pela NVIDIA, não por software | `eglinfo` pelo socket aninhado e `nvidia-smi` | Verificado |
| R4 | Fechamento pela janela não deixa processo nem socket | Lista de processos e sockets após o fechamento | Verificado; o proprietário fechou com Alt+F4, código 0, sem resíduos |
| R5 | Segunda abertura sem conflito e encerramento pelo processo iniciado | Repetição com encerramento por sinal ao PID iniciado | Verificado, com ressalva sobre o código de saída |
| R6 | GNOME intacto | Comparação antes/depois: processo, `gsettings`, arquivos KDE em `~/.config`, `org.kde.KWin` no barramento | Verificado, com ressalva sobre o Nautilus |

## Referência visual e estados

Não se aplica. A janela é uma superfície vazia do compositor; nenhum elemento do design é exibido.

## Arquitetura e capacidades

- `tools/run-nested.sh` usa o backend Wayland do KWin, barramento D-Bus de sessão próprio e diretórios XDG em `.orla-dev/`.
- Versões verificadas: KWin 6.8.4, Qt 6.12.1, KDE Frameworks 6.33, Mutter 51.2, driver NVIDIA 620.85.02.
- Dependência do anfitrião: o Mutter não anuncia `zxdg_decoration_manager_v1`, portanto não se espera barra de título na janela.

## Riscos, segurança e recuperação

- Não usa privilégios, `--replace`, `--drm`, `killall` ou `pkill`. Só o processo iniciado nesta prova pode ser encerrado.
- A janela não é uma sandbox: barramento de sistema, GPU, home e privilégios do usuário continuam compartilhados.
- Retorno: encerrar o processo. O único resíduo previsto é `.orla-dev/`, ignorado pelo Git e mantido até decisão do proprietário.

## Plano de testes

1. `python3 tools/test_run_nested.py` (comandos falsos; não valida o compositor real).
2. `bash tools/run-nested.sh --check`.
3. Integração real: abrir, consultar, fechar pela janela, reabrir, encerrar pelo processo.
4. Comparação do estado do anfitrião antes e depois.

## Evidências e limitações

Execução em 2026-12-22, CachyOS, kernel 7.3.9-1-cachyos, GNOME 51.2 Wayland, monitor 2560 × 1080 em escala 1.

| Verificação | Resultado |
|---|---|
| `python3 tools/test_run_nested.py` | 7 testes, todos passaram (comandos falsos) |
| `bash tools/run-nested.sh --check` | Passou, sem iniciar o compositor |
| 1ª abertura | Saída 1440 × 900, 59,978 Hz, escala 1; encerrada com código 0 |
| 2ª abertura | Mesmos protocolos e saída; encerrada por `SIGINT` ao processo do KWin, código 2 |
| Renderizador | NVIDIA GeForce RTX 4060 Ti, OpenGL 4.6, driver 620.85.02 |
| Mensagens do KWin (`journalctl _COMM=kwin_wayland`) | 7 por execução, sem erros: socket criado, ícone de janela não suportado pelo Mutter e sequências repetidas do arquivo Compose pt_BR |
| Resíduos após cada execução | Nenhum processo, socket ou coredump |
| Anfitrião antes/depois | Mesmo processo `gnome-shell`, `gsettings` idêntico, nenhum arquivo KDE em `~/.config`, nenhum `org.kde.KWin` no barramento |
| `python3 tools/validate-package.py` | Passou; 96 referências intactas |

### Protocolos anunciados pelo KWin 6.8.4 aninhado (relevantes para as próximas provas)

- Presentes: `zwlr_layer_shell_v1` v5, `ext_background_effect_manager_v1` v1, `org_kde_plasma_window_management` v21, `org_kde_plasma_virtual_desktop_management` v4, `zxdg_decoration_manager_v1` v2, `kde_output_management_v2` v22, `wp_fractional_scale_manager_v1` v1, `ext_idle_notifier_v1` v2, `zkde_screencast_unstable_v1` v6, `xdg_session_manager_v1` v1.
- Ausentes: `zwlr_foreign_toplevel_manager_v1`, `ext_foreign_toplevel_list_v1` e `ext_session_lock_manager_v1`.
- Protocolo anunciado não prova funcionamento. Desfoque, decoração e camadas dependem das provas próprias.

### Validação do proprietário

Em 2026-12-22, o proprietário confirmou que a janela abriu vazia, com fundo preto, que a fechou com Alt+F4 e que o GNOME continuou respondendo normalmente.

### Ressalvas

1. **Interfaces restritas:** um cliente comum (`/usr/bin/python3.14`, sem desktop entry que o autorize) enxergou `org_kde_plasma_window_management`, `org_kde_kwin_fake_input` e `zkde_screencast_unstable_v1`. O texto `X-KDE-Wayland-Interfaces` não foi encontrado em `kwin_wayland` nem em `libkwin.so.6`. Isso diverge de `docs/arquitetura.md` e do aceite da prova "Janelas reais". Não foi testado se as operações dessas interfaces são aceitas; investigar antes daquela prova.
2. **Código de saída 2:** ocorreu no encerramento por `SIGINT`. O socket foi removido, o que indica saída ordenada, mas a origem do código não foi confirmada. Scripts futuros não devem tratar apenas 0 como sucesso sem investigar isso.
3. **Nautilus:** `org.gnome.Nautilus` e `org.freedesktop.FileManager1` estavam no barramento antes e não depois. A prova não interagiu com o Nautilus; a causa não foi determinada.
4. **Resíduo previsto:** duas pastas de sessão em `.orla-dev/`, 13 MB no total, ignoradas pelo Git e mantidas.
5. **Não testado:** entrada de teclado e ponteiro, redimensionamento, outros tamanhos, XWayland, duas saídas e qualquer cliente dentro da janela.
