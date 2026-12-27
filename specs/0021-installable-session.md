# SPEC 0021 — Sessão que se instala ao lado das outras

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Etapa do roteiro: 6 (Sessão completa, login, bloqueio e portais), parte 1 de 4
- Depende de: SPECs 0010, 0012 e 0014
- ADRs relacionados: 0001, 0004, 0006 e 0014

## Problema e objetivo

Hoje o Orla só abre por um roteiro de desenvolvimento, dentro de uma janela. Para ser uma sessão de verdade, ele precisa de um programa que o gerenciador de login possa chamar, de arquivos no lugar certo e de uma recuperação que funcione quando o compositor ou o shell falha. O objetivo é deixar isso pronto e testado **sem instalar nada no computador do proprietário**.

## Escopo

1. **`orla-start`**, o programa que o gerenciador de login chama: confere o que falta, prepara o ambiente, inicia o KWin e o shell e desfaz tudo ao sair.
2. **Recuperação.** O KWin que cai volta sem encerrar a sessão. O shell que cai ou trava volta.
3. **Configuração separada.** O KWin do Orla não lê nem escreve o que o Plasma usa.
4. **systemd e D-Bus.** Alvo próprio da sessão, programas que iniciam com ela e ambiente limpo na saída.
5. **Instalação pelo CMake**, conferida numa cópia do sistema que só existe durante o teste.

**Fora do escopo**

- Instalar de verdade, entrar pelo GDM e trocar de sessão: pedem aprovação e um ambiente dedicado.
- Tela de bloqueio (parte 2), portais (parte 3), entrada e contas (parte 4).
- Pacote para o CachyOS: Etapa 8.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Sem o programa de bloqueio do KWin, sem a tela de bloqueio do Orla ou sem outra parte essencial, a sessão não inicia e diz o que falta | `session_start` (`missingParts`) e `session_nothing_to_lock_with` | Atendido |
| R2 | `orla-start` recusa iniciar dentro de outra sessão gráfica, sem mudar o ambiente dela | `session_start` (`refusal`) e `session_inside_another_session` | Atendido |
| R3 | O KWin recebe a configuração do Orla, `QT_IM_MODULES=compose` e nunca `--no-lockscreen`. Os aplicativos recebem o ambiente da pessoa | `session_start` e `session_environment` | Atendido |
| R4 | O KWin guarda a configuração dele em lugar próprio. Ponteiro e luz noturna do Orla vão para lá | `session_environment`, com a luz noturna ligada; `night_light` (`ownPlaceOfTheCompositor`) | Atendido |
| R5 | KWin derrubado volta em segundos, o shell reaparece e a sessão continua | `session_compositor_fails` | Atendido |
| R6 | Shell travado é percebido, encerrado e aberto de novo. Um shell só ocupado não é encerrado | `session_start` (`silentShell`, `aliveShell`) e `session_shell_hangs` | Atendido |
| R7 | Ao sair, o ambiente publicado no systemd é retirado e o alvo da sessão para | `session_environment` | Atendido |
| R8 | A instalação põe cada arquivo no lugar previsto. Nada aponta para a pasta de construção nem para dentro do projeto | `session_files`, contra `tests/session/installed_files.txt` | Atendido |
| R9 | A sessão instalada abre com o shell, a moldura, os efeitos e as Configurações a partir dos arquivos instalados | `session_opens` | Atendido |
| R10 | `tools/check.sh` completo; computador do proprietário inalterado | Comparação antes e depois | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Quem inicia o KWin | `kwin_wayland_wrapper`, do pacote `kwin` | Ele guarda o endereço da sessão e reabre o KWin depois de uma queda. Os programas que sabem reconectar continuam abertos |
| Quem inicia o shell | `orla-session`, que já existe, como filho de `orla-start` | A política de reabertura já está testada. Unidades do systemd para o shell trariam uma segunda política |
| systemd | Só um alvo, `orla-session.target`, pedido pelo D-Bus da sessão | É o que liga `graphical-session.target`, os portais e os programas de início automático. O D-Bus permite testar sem tocar no systemd da máquina |
| Sem systemd | A sessão abre assim mesmo e registra | Falta conforto, não segurança |
| Início dentro de outra sessão | Recusado, com mensagem | Publicaria o endereço errado para a sessão aberta. Já aconteceu durante o desenvolvimento |
| Configuração do KWin | `~/.config/orla/compositor`, só para o processo dele | Quem alterna com o Plasma não pode encontrar o KWin mudado, nem o contrário |
| Shell travado | O shell avisa a cada 5 s por um canal próprio; sem aviso por 30 s, é encerrado | Uma barra que não responde é o mesmo que uma sessão perdida |
| Copiar o sistema no teste | `bwrap` com uma camada temporária sobre `/usr` | Prova os caminhos reais sem escrever em `/usr` |

## Projeto

| Parte | O que faz |
|---|---|
| `src/session/requirements` | O que precisa existir antes de iniciar |
| `src/session/session_environment` | Ambiente do KWin, dos aplicativos e do systemd |
| `src/session/start.cpp` | `orla-start` |
| `src/session/heartbeat` | Sinal de vida do shell, dos dois lados |
| `src/lock/package` | A tela de bloqueio da SPEC 0010, que passa a ser instalada. A parte 2 a completa |
| `resources/login` | Entrada do gerenciador de login e alvo do systemd |
| `resources/session` | O que a sessão pede ao KWin e ao bloqueio |
| `tests/session` | Início, falhas, ambiente e arquivos instalados |

## Segurança e reversão

- `orla-start` não pede privilégio, não executa shell e chama os programas pelo caminho completo.
- Só `/usr/share/wayland-sessions/orla.desktop` torna o Orla visível no login. Retirar o arquivo o esconde, sem tocar nas outras sessões.
- Os testes usam um barramento próprio, com um systemd inventado. Nenhum deles alcança o da máquina.

## Evidências e limitações

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

### Recuperação (R5, R6)

| Situação | Resultado |
|---|---|
| KWin derrubado | Orla de volta em 1,2 a 1,4 s, com o mesmo `orla-session` |
| O shell | Termina com o KWin e é aberto de novo pelo supervisor, já com as janelas do KWin novo |
| Configurações abertas durante a queda | Continuam abertas, com a mesma imagem ponto a ponto |
| Shell parado por 15 s | Não é encerrado |
| Shell parado de vez | Encerrado e reaberto depois de 30 s |
| Fim da sessão | Em menos de 1 s, sem processo, variável ou alvo do Orla para trás |

### Problemas que os testes acharam

1. Depois da queda do KWin, as Configurações voltavam sem ícones e sem miniaturas: o Qt não refaz as formas vetoriais quando perde o contexto gráfico. Agora as janelas do Orla as refazem.
2. O pedido de encerramento derrubava o `orla-start` antes da limpeza, porque chegava à linha de execução do D-Bus. Corrigido.
3. O KWin informa um `DISPLAY` vazio quando não oferece X11, e ele era publicado assim. Corrigido.
4. Os binários guardavam o caminho do projeto. Não guardam mais.

### Limitações

- Nada foi instalado no computador do proprietário. A sessão real, aberta pelo GDM com senha, foi provada na máquina virtual (SPEC 0037). Ela mostrou que a moldura das janelas ignorava as preferências da pessoa: o KWin tem uma pasta de preferências própria. Agora um atalho dentro dela, `orlarc`, leva às da pessoa (`session_start`, `session_frame_follows_the_person`).
- O systemd dos testes daqui é inventado. O alvo de verdade foi iniciado e encerrado na máquina virtual.
- Alguns programas fecham quando o KWin cai, porque não sabem reconectar. O Alacritty é um deles.
- A sessão pede os serviços do computador, que os testes daqui não alcançam. Rede, energia, discos e contas foram repetidos na máquina virtual, sem aparelhos físicos.
