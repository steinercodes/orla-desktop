# ADR 0014 — Início da sessão, recuperação e arquivos instalados

- Estado: adotada em 2026-12-23, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Origem: SPEC 0021

## Contexto

Uma sessão gráfica precisa de alguém que inicie o KWin, conte aos outros programas onde ele está, abra o shell e desfaça tudo no fim. O Plasma faz isso com `startplasma-wayland`, que também inicia o que o Orla não usa. E o computador do proprietário já tem outra sessão, que não pode mudar.

## Decisão

| Assunto | Decisão | Motivo |
|---|---|---|
| Programa do login | `orla-start`, próprio, sem privilégio e sem shell | Só precisa de ordem, ambiente e limpeza. Um roteiro de shell leria arquivos da conta |
| Compositor | `kwin_wayland_wrapper`, do pacote `kwin` | Ele guarda o endereço da sessão, e os programas que sabem reconectar sobrevivem à queda do KWin |
| Como saber que o KWin abriu | O próprio KWin executa `orla-start --ready`, que responde pelo D-Bus | É o único que conhece os endereços do Wayland e do X11. Não há espera por tempo |
| Shell | `orla-session`, que já existia, filho de `orla-start` | Uma só política de reabertura |
| Shell travado | Um aviso a cada 5 s por um canal herdado. Sem aviso por 30 s, é encerrado e reaberto | `WatchdogSec` do systemd faria o mesmo, mas só para uma unidade dele |
| systemd | Um alvo, `orla-session.target`, pedido pelo D-Bus | Liga `graphical-session.target`, os portais e o início automático. Sem systemd, a sessão abre e registra a falta |
| Configuração do KWin | `~/.config/orla/compositor`, só para o processo dele. Os padrões do Orla ficam em `/usr/share/orla/compositor` | O Plasma e o Orla podem alternar sem um mudar o outro |
| Preferências do Orla dentro do KWin | Um atalho, `orlarc`, na pasta do KWin, que leva ao da pessoa | A moldura e os cantos são desenhados dentro do KWin e leem a pasta dele. Sem o atalho, ignoravam tema, destaque e estilo. Achado na máquina virtual (SPEC 0037) |
| Quem muda o KWin pelo Orla | Uma só função, `openCompositorConfig`, com o aviso enviado pelo Orla | O KConfig não avisa ninguém quando o arquivo tem lugar próprio |
| Dentro de outra sessão | Recusa, antes de mudar qualquer coisa | Publicaria o endereço errado para a sessão aberta |
| Sem parte essencial | Recusa e diz qual falta | Sem o programa de bloqueio, o KWin abriria uma sessão bloqueada (ADR 0004) |
| Pasta de construção | Com a mesma forma da instalação: `bin`, `lib/orla`, `qml`, `plugins` e `share` | Cada programa encontra os arquivos a partir do próprio lugar, sem caminho gravado |

## Consequências

- `orla-start` depende de argumentos do `kwin_wayland_wrapper`. Os testes de `tests/session` precisam rodar a cada versão nova do KWin.
- Um programa que não sabe reconectar fecha quando o KWin cai. Isso vale para qualquer ambiente sobre o KWin.
- Na sessão instalada, "Atalhos", monitores e regras do KWin do Orla não são os do Plasma.
- O shell que a pessoa parou num depurador é encerrado em 30 s. Para depurar, abra-o sem `orla-session`.

## Alternativas recusadas

| Alternativa | Motivo |
|---|---|
| `startplasma-wayland` com outra configuração | Inicia serviços do Plasma e define `KDE_FULL_SESSION` |
| Unidades do systemd para o KWin e o shell | Exigiria systemd e duplicaria a política de reabertura |
| Usar o `kwinrc` comum | O Orla mudaria a moldura, os atalhos e os efeitos do Plasma |

## Reversão

Retirar `/usr/share/wayland-sessions/orla.desktop` esconde o Orla do login. Retirar os outros arquivos o remove. As outras sessões não são tocadas.

## Fontes

- Código do KWin 6.8.4: `src/helpers/wayland_wrapper` e `src/main_wayland.cpp`
- `systemd.special(7)`: `graphical-session.target` e `xdg-desktop-autostart.target`
