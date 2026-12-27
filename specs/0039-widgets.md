# SPEC 0039 — Widgets removíveis e o widget de desempenho

- Estado: implementada em 2026-12-26, a pedido do proprietário; aguarda a revisão dele
- Data: 2026-12-26
- Etapa do roteiro: 8 (Distribuição e qualidade)
- Depende de: SPEC 0012, 0014 e 0018

## Problema e objetivo

O relógio e a agenda da área de trabalho só saíam pelo menu dela ou pelas Configurações, e nada neles dizia isso. O proprietário pediu, depois de usar o Orla, que se possa removê-los como widgets, e um novo com o uso do computador: CPU, memória, GPU "quando tiver" e, mais discretas, três temperaturas.

## Escopo

1. **Remover.** Com o ponteiro sobre um widget, aparece no canto o mesmo botão redondo que fecha janelas na visão geral. O botão direito abre um menu com "Remover da área de trabalho" e o atalho para as Configurações. Uma mensagem diz onde trazê-lo de volta.
2. **Trazer de volta.** Pelo menu da área de trabalho (relógio, agenda e desempenho) ou em Configurações, Aparência (os quatro).
3. **Desempenho.** Uso da CPU, da memória e da GPU, em porcentagem e com uma barra, e até três temperaturas em uma linha pequena.

**Fora do escopo:** arrastar os widgets para outro lugar, gráficos com o passado, lista de programas e controle de ventoinhas.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | O botão de remover só aparece com o ponteiro sobre o widget. Um clique no resto dele ainda abre o aplicativo | `qml_shell` (`widgetsAreTakenAway`), `shell_widgets_taken_away_and_back` | Atendido |
| R2 | O que foi removido continua removido na próxima sessão, e volta pelo menu ou pelas Configurações | `shell_widgets_taken_away_and_back`, `desktop` (`everyPreferenceIsKept`) | Atendido |
| R3 | CPU, memória, GPU e temperaturas são as do computador. O que ele não informa não aparece, nem com zero | `load`, `qml_shell` (`performanceIsRead`) | Atendido |
| R4 | A leitura não prende a interface, e só acontece com o widget na área de trabalho e a tela desbloqueada | `load` (`onlyWhileActive`, `slowReader`); consumo em "Evidências" | Atendido |
| R5 | Cabe com a letra de 85% a 135%. Sem lugar para todos no monitor, o de desempenho cede o seu | `qml_shell` (`performanceFitsItsWidth`, `performanceGivesItsPlace`), `shell_widgets_small_monitor` | Atendido |
| R6 | Um leitor de tela ouve os nomes, as porcentagens e as temperaturas | `qml_shell` (`performanceIsRead`) | Atendido |

## Referência visual

O protótipo não tem o widget de desempenho nem o botão de remover. Nada foi inventado: cartão, título e margens de `.wgt`; nome e valor de `.osd`; espessura da barra igual à de "Som saindo agora", no painel de som de `design/Main.dc.html`; temperaturas em `--f0`, a menor letra; botão `.ovx`. O único valor novo é a distância de 5 px entre o nome e a barra (`Theme.performanceBarGap`). `design/` continua intocado.

## Decisões

| Tema | Decisão | Alternativa e motivo |
|---|---|---|
| De onde vêm os dados | `/proc/stat`, `/proc/meminfo`, `/sys/class/hwmon` e `/sys/class/drm`, interfaces estáveis do kernel | `ksystemstats`, do KDE: um serviço a mais sempre aberto, e que traz o Kirigami e outras bibliotecas para ler cinco arquivos |
| NVIDIA | NVML, a biblioteca pública do driver, aberta só quando há uma placa NVIDIA. Não é dependência do pacote | O driver não informa nada em `/sys`; chamar `nvidia-smi` a cada 2 s abre um programa por vez |
| Intel | O uso da GPU não aparece | O kernel só o informa a programas com privilégio |
| Segunda placa de um notebook | Não é lida quando pode dormir e não tem monitor ligado | Cada pergunta a acordaria, e gastaria bateria |
| Quais temperaturas | Processador, placa de vídeo e disco NVMe. Na falta de um deles, a da placa-mãe | Todos os sensores: dezenas, muitos sem nome útil |
| Ritmo | 2 s; 6 s na economia de energia; o disco, a cada 10 leituras | Perguntar ao disco a todo momento o impede de descansar |
| Movimento das barras | Nenhum | Animar a cada 2 s redesenharia o vidro sem parar |
| Valor inicial | Ligado | O proprietário o pediu; removê-lo é um clique |

## Riscos e recuperação

Só leitura, sem privilégio, e nada é guardado nem escrito no registro. Um driver que não responde segura só a leitura, em outra linha de execução: não há uma segunda pergunta enquanto a primeira não volta.

## Evidências

Em 2026-12-26, no computador do proprietário (24 linhas de execução, RTX 4060 Ti, NVMe), numa sessão aninhada:

- Valores reais das três barras e das três temperaturas. Capturas conferidas no claro, no escuro, em alto contraste com letra a 135% e sem vidro.
- Com o widget, o shell usa 0,31% de um núcleo em repouso; sem ele, 0,00% (16 s de medida cada, versão de desenvolvimento).

## Limites conhecidos

- A máquina virtual não tem GPU nem sensores: nela aparecem só CPU e memória.
- Os widgets não recebem o teclado, como antes. Pelo teclado, eles saem e voltam pelas Configurações ou pelo menu da área de trabalho.
