# SPEC 0019 — Energia e telas

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Etapa do roteiro: 5 (Painéis e serviços reais), parte 4 de 5
- Depende de: SPECs 0012 a 0018
- ADRs relacionados: 0006, 0010, 0011 e 0012

## Problema e objetivo

Falta ao Orla o que o protótipo mostra sobre energia: bateria na barra e no painel, modo de economia, suspender, reiniciar e desligar. Falta também configurar os monitores, que o protótipo não prevê e a arquitetura pede. O objetivo é usar os serviços reais, sem que uma sessão de desenvolvimento possa desligar a máquina.

A parte 5 trata de discos, permissões administrativas e programas em segundo plano.

## Escopo

**1. Bateria.** Desenho na barra, com porcentagem opcional, texto no rodapé do painel rápido, resumo no início das Configurações e em Sobre. Aviso com 20% e com 5%.

**2. Modo de energia.** "Equilibrado" e "Economia", como no protótipo, também no início das Configurações. "Economia" muda o perfil do computador e tira o vidro e as animações do Orla.

**3. Seção Energia.** Bateria, consumo e descanso, com "Apagar a tela".

**4. Suspender, reiniciar e desligar.** No menu da engrenagem (SPEC 0043; antes, no menu do Orla), no rodapé do menu de aplicativos e do painel rápido, com a pergunta do protótipo antes de reiniciar e desligar.

**5. Telas.** Resolução, frequência, escala, rotação, posição, tela principal e telas ligadas. Uma mudança não confirmada em 15 s é desfeita.

**Fora do escopo**

- Bloquear, trocar de conta, bloqueio automático, suspender sozinho, botão de energia e tampa: Etapa 6, porque dependem da tela de bloqueio e da sessão real.
- Hibernar: o protótipo não tem.
- Cor calibrada, HDR e taxa variável: o KWin decide.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Bateria na barra, rodapés e seção Energia iguais ao protótipo, até 1 px | `shell_drawing` (parte `power`), `qml_settings` (`placesOfThePrototype`) | Atendido |
| R2 | Bateria, carga e tempo são os do UPower e acompanham mudanças | `power` e `shell_power_battery` | Atendido |
| R3 | Computador sem bateria não mostra desenho nem número de bateria | `power` e `shell_drawing`, que desenha as outras partes sem bateria | Atendido |
| R4 | Um aviso com 20% e outro com 5%, sem repetição; some ao carregar | `own_notices` (`batteryOfTheComputer`) e `shell_power_battery` | Atendido |
| R5 | O modo muda o perfil do computador e o visual do Orla, e acompanha outro programa | `power` e `shell_power_modes` | Atendido |
| R6 | Reiniciar e desligar sempre perguntam. Janela que não fecha interrompe tudo, e a pessoa é avisada | `shell_power_turns_off`, `_window_that_stays` e `_from_the_panels` | Atendido |
| R7 | Programa que impede a ação aparece na pergunta, com o motivo que ele informa | `power` (`findsWhatBlocks`) e `shell_power_blocked` | Atendido |
| R8 | Numa sessão de desenvolvimento com os serviços da máquina, nenhuma ação de energia é enviada | `power` (`neverInDevelopment`) | Atendido |
| R9 | A tela apaga depois do tempo escolhido e acende com teclado ou mouse. Vídeo em reprodução a mantém acesa | `shell_displays_turns_the_screen_off` e `_video_keeps_the_screen_on` | Atendido |
| R10 | As telas mudam de verdade no KWin e continuam assim depois de reabrir | `shell_displays_places`, `_from_the_settings` e `_next_session` | Atendido |
| R11 | Mudança não confirmada em 15 s volta ao que era, também se as Configurações fecharem ou caírem | `displays` (`goesBackOnItsOwn`) e `shell_displays_goes_back`, em que o programa que pediu a mudança já terminou | Atendido |
| R12 | A última tela ligada não pode ser desligada, e nenhuma tela fica separada das outras | `display_layout`, `displays` (`neverTheLastOne`) e `shell_displays_refuses` | Atendido |
| R13 | Tudo por teclado e com nome para leitor de tela; texto de 85 a 135% | `qml_settings`, `qml_quick` e `shell_power_from_the_panels` | Atendido |
| R14 | Nenhum consumo parado; `tools/check.sh` completo; computador do proprietário inalterado | Medidas e comparação antes e depois | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Computador sem bateria | O desenho some da barra e do rodapé. A seção Energia continua, sem o grupo Bateria | Mostrar uma bateria que não existe seria simular hardware |
| Modo "Desempenho" | Aparece ao lado dos dois do protótipo quando o computador o oferece | Outro programa pode tê-lo ligado, e o Orla mostraria um estado falso |
| Texto das perguntas | "Desligar o computador?" e "As janelas abertas serão fechadas. Salve antes o que estiver aberto nelas." | O protótipo desligava só a si mesmo e garantia que tudo estava salvo, o que aqui não é verdade |
| Antes de desligar | O Orla pede a cada janela que feche. Só depois chama o serviço | Um programa com algo por salvar precisa poder perguntar |
| Programa que impede | A pergunta mostra quem é e o motivo, e só tem "Fechar" | O serviço recusaria o pedido |
| O que pede confirmação da tela | Resolução, frequência, escala, rotação, ligar, desligar e repetir a imagem. Posição e tela principal mudam na hora | Só as primeiras podem deixar a pessoa sem imagem |
| Sessão de desenvolvimento | Ações de energia só com o serviço simulado ou na sessão instalada | Um engano desligaria a máquina de trabalho |
| "Apagar a tela" | Linha nova em Descanso: 10 minutos por padrão, ou nunca | Sem ela, o monitor nunca apagaria |
| Quem volta a tela | O shell guarda a configuração anterior e conta os 15 s | As Configurações podem fechar ou cair com a tela ilegível |
| Posição das telas | Lista: à direita, à esquerda, acima ou abaixo de outra, ou a mesma imagem | Usa um controle que já existe, sem desenhar um novo |

## Projeto

| Parte | O que faz |
|---|---|
| `src/services/battery` | Lê o `DisplayDevice` do UPower |
| `src/services/power_mode` | Lê e muda o perfil no power-profiles-daemon; guarda a escolha do Orla |
| `src/services/power_actions` | `CanSuspend`, `CanReboot`, `CanPowerOff`, impedimentos e as três ações do login1 |
| `src/shell/idle_screen` | KIdleTime e KScreenDpms: apaga. O KWin acende com qualquer entrada |
| `src/services/displays` | Telas pelo libkscreen, com a mesma porta do brilho |
| `src/services/display_layout` | Posições, sem vãos nem sobreposição |
| `src/services/display_keeper` | No shell: muda, espera a resposta por 15 s e desfaz |
| `src/shell` | Pergunta, rodapés, fechamento das janelas e o retorno de 15 s |
| `apps/settings` | Seções Energia e Tela |

## Segurança e privacidade

- As ações passam pelo login1 e pelo polkit. O Orla não executa comando nem pede senha.
- O texto de um impedimento vem de outro programa: aparece sem formatação e com tamanho limitado.
- Em desenvolvimento, a recusa é o padrão. Só a variável de serviços simulados ou o nome da sessão instalada a retiram.
- Os testes usam um login1, um UPower e um serviço de perfis simulados, num barramento próprio.

## Reversão

Reverter o commit. A configuração de telas fica com o KWin, no perfil da sessão. O perfil de energia escolhido continua valendo, porque o serviço o guarda: `powerprofilesctl set balanced` o devolve.

## Evidências e limitações

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

### Fidelidade (R1)

Mesma página no protótipo e no Orla, com os mesmos dados e bateria em 86%: lugar e tamanho com até 1 px de diferença.

### Medições (R14)

Versão de entrega, na RTX 4060 Ti, com `python3 tests/shell/measure_quick.py release`:

| Situação | Resultado |
|---|---|
| Parado, com o painel fechado e aberto | 0,0% de um núcleo |
| Do clique ao painel na tela | 87 a 127 ms, com o tempo da própria medida |
| Tecla de volume presa, 100 passos | shell 8,4%, KWin 3,6% |
| Memória própria do shell no início e depois de 100 aberturas | 261 e 266 MiB |
| Som mono ligado, em silêncio e tocando | 0,0% e 1,2% no filtro, com 5 MiB |

### Defeitos encontrados pelos testes

| Defeito | Correção |
|---|---|
| Com duas telas e 125% na da esquerda, o shell travava: uma janela de 1 px, na divisa, alternava de escala sem parar | Reservas de borda com 4 px. 144 combinações de escala e posição sem repetição, e um teste permanente |
| As Configurações mostravam a tela errada como principal, porque o KWin conta a partir de zero | A principal é a primeira da ordem, e a ordem é refeita antes de cada mudança |
| Um ponteiro parado onde um menu abria roubava a marca de quem usava o teclado | O menu só segue o ponteiro que se move |

### Diferenças em relação ao protótipo

| Protótipo | Orla | Motivo |
|---|---|---|
| Rodapé do menu de aplicativos com a foto da pessoa e "Bloquear" | Configurações, Reiniciar e Desligar | Foto e bloqueio dependem da Etapa 6 |
| "Bloqueio automático" na seção Energia | "Desligar a tela" | O bloqueio é da Etapa 6 |
| Bateria sempre desenhada | Só quando o computador tem uma | Não simular hardware |

### Limitações

- O computador do proprietário não tem bateria: ela foi vista com o serviço simulado e, na máquina virtual, com uma bateria simulada pelo kernel (SPEC 0037).
- Resolução e frequência foram conferidas com telas inventadas, porque a tela virtual do KWin só tem um modo. A máquina virtual mudou a resolução de verdade e ligou e desligou um segundo monitor. Falta o monitor real.
- Suspender, reiniciar e desligar de verdade foram provados na máquina virtual, não num computador físico.
- Se o shell cair durante os 15 segundos, a mudança de tela não é desfeita sozinha.
