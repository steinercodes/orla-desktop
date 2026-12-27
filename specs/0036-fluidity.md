# SPEC 0036 — Fluidez

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-24
- Etapa do roteiro: 8 (Distribuição e qualidade)
- Depende de: SPEC 0012 a 0018
- ADRs relacionados: 0006, 0007

## Problema e objetivo

Ao usar o Orla numa janela, o proprietário pediu mais fluidez. Até aqui só se media consumo em repouso e tempo de abertura; ninguém media os quadros. O objetivo é que todo movimento acompanhe a taxa do monitor e que toda ação tenha resposta imediata, sem mudar o design.

## Escopo

1. Uma medição de cada quadro que o KWin mostra durante as ações do dia a dia.
2. A correção do que ela mostrar no Orla.

**Fora do escopo:** o KWin e o driver de vídeo, que o Orla não modifica; mudar durações, curvas ou efeitos do design.

## Requisitos e critérios de aceite

Medidos na versão de entrega, em 2560 × 1080 a 60 Hz (o monitor do proprietário), em sessão aninhada sem janela, com a máquina quieta. O que abre é medido depois de 2 s de repouso: a placa de vídeo está dormindo, como quando a pessoa chega ao computador.

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Todo movimento perde no máximo 1 quadro em 50 | `tests/shell/measure_frames.py` | Em parte: a visão geral perde mais logo depois de um repouso. Ver as limitações |
| R2 | A resposta a uma tecla ou clique aparece em até 2 quadros (33 ms), em mediana | `measure_frames.py` | Em parte: apagar uma letra na busca leva de 25 a 42 ms, conforme a medição |
| R3 | A primeira abertura de cada painel é tão rápida quanto as outras | Quadro a quadro, na primeira abertura | Atendido |
| R4 | A preparação das janelas não aparece, não toma o teclado nem o ponteiro, e não impede de abrir uma delas | `shell_keyboard_windows_prepare_unnoticed`, `shell_keyboard_menu_opens_while_windows_prepare` | Atendido |
| R5 | A sombra das janelas é idêntica à de antes | Comparação ponto a ponto, 16 combinações de tema, foco e raio | Atendido |
| R6 | O uso do processador em repouso não aumenta | `tests/shell/measure.py release` | Atendido |

## O que foi encontrado

| Causa | Efeito | Correção |
|---|---|---|
| A sombra da janela ativa era descartada sempre que nenhuma janela a usava, o que acontece a cada troca de foco, e recalculada dentro do KWin | **A tela inteira parava** de 80 a 240 ms ao minimizar, trocar de área ou fechar a visão geral | As sombras ficam guardadas enquanto houver uma moldura (`SharedShadows`) |
| O cálculo somava 325 linhas por ponto, quase todas iguais | 76 ms por sombra | Só as linhas dos cantos são somadas uma a uma: 6 ms, mesmo resultado |
| Cada janela do shell cria a sua conexão com a placa de vídeo quando aparece pela primeira vez, e nesses 30 ms as outras também esperam | A primeira abertura do menu levava 174 ms, e a dos painéis cerca de 50 ms | Logo depois da entrada, cada janela aparece uma vez, sem nada visível, sem teclado e sem ponteiro (`LayerSurface.rehearse`). Leva 1,1 s ao todo |
| O menu refazia todos os itens a cada abertura e a cada letra da busca | Até 50 ms de espera | Os itens ficam prontos, e só muda o que é diferente (`EntryModel`) |
| As quatro faixas invisíveis que reservam as bordas também usavam a placa de vídeo | 30 ms e 12 MiB cada uma, na entrada | Usam uma imagem comum, sem placa de vídeo (`Reservation`) |
| Uma janela escondida guardava a última imagem | 33 MB de memória de vídeo cada uma | Devolve a imagem ao se esconder |
| Configurações perguntava ao KWin por um atalho de cada vez | 59 ms na abertura | Pergunta todos juntos: 15 ms |
| Ao abrir o menu, o ícone que estava por acaso sob o ponteiro subia, animado, enquanto a placa ainda acordava | Esse movimento caía a 30 quadros por segundo em 1 de cada 3 aberturas | O ícone já aparece levantado. O estado final é o do design |
| `tools/run-orla.sh` abria a versão de depuração | Tudo mais lento do que um Orla instalado | Abre a de entrega; `--debug` abre a outra |

## Medições

**Resposta**: da tecla, ou do fim do clique, ao primeiro quadro diferente; mediana e pior caso. **Perdidos**: quadros que faltaram, sobre os mostrados durante o movimento.

| Ação | Resposta | Perdidos |
|---|---|---|
| Abrir o menu | 29 / 38 ms | aparece inteiro, sem movimento |
| Rolar o menu | 11 / 13 ms | 2 / 194 |
| Passar o ponteiro pelo menu | 8 / 17 ms | 1 / 212 |
| Escrever e apagar na busca | 25 / 36 e 42 / 50 ms | 1 / 71 e 1 / 57 |
| Abrir o painel rápido | 19 / 29 ms | 1 / 71 |
| Abrir o calendário | 20 / 29 ms | 0 / 72 |
| Encaixar uma janela | 17 / 32 ms | 0 / 129 |
| Arrastar uma janela | 10 ms | 0 / 239 |
| Trocar de área | 7 / 13 ms | 0 / 382 |
| Minimizar e trazer de volta | 21 / 28 e 19 / 23 ms | 0 / 45 e 0 / 51 |
| **Abrir a visão geral, depois de um repouso** | 16 / 38 ms | **10 / 150** |
| Fechar a visão geral | 11 / 19 ms | 4 / 149 |
| Trocar o tema | 31 / 43 ms | 0 / 136 |
| Passar o ponteiro pela doca e pela barra | 5 / 16 ms | 1 / 482 e 0 / 363 |
| Rolar Configurações, Arquivos (1.500 itens) e Galeria (300 fotos) | 11 a 16 ms | 0 / 1.570 |
| Trocar de página em Configurações | 22 / 50 ms | 0 / 132 |

**Antes das correções**, com o mesmo método mas sem o repouso, o que era mais favorável:

| Ação | Antes | Agora |
|---|---|---|
| Primeira abertura do menu | 174 ms | cerca de 30 ms |
| Abrir o menu, mediana e pior caso | 53 / 148 ms | 29 / 38 ms |
| Começo do movimento ao voltar à área anterior | 80 a 244 ms | 7 a 13 ms |
| Começo do movimento ao minimizar | 85 a 240 ms | 21 a 28 ms |
| Começo do movimento ao fechar a visão geral | até 250 ms | 11 a 19 ms |

Os quadros perdidos de antes não estão na tabela: foram contados por outro critério, e a comparação enganaria.

**O que a medição ensinou a não contar.** Um intervalo entre dois quadros só é uma perda se algo deveria estar se movendo. Na busca, os arquivos aparecem 150 ms depois da letra, porque o Orla espera a pessoa parar de escrever antes de procurar. Na troca de janelas, nada acontece até o Alt ser solto.

**Abertura dos aplicativos**, até o primeiro quadro: 150 a 245 ms, e 290 ms em Configurações (antes 320). Perto de 150 ms são o Qt e o driver de vídeo criando a primeira conexão.

**Memória do shell**, em 2560 × 1080 e já assentada:

| | Própria, antes | Própria, agora | De vídeo, antes | De vídeo, agora |
|---|---|---|---|---|
| Depois da entrada | 265 MiB | 357 MiB | 94 MB | 107 MB |
| Depois de abrir tudo | 374 MiB | 395 MiB | 232 MB | 164 MB |

É o preço das aberturas imediatas: 92 MiB a mais logo na entrada, que antes só apareciam com o uso. Em repouso, até 0,13 % de um processador, como antes.

## Limitações

- **Visão geral depois de um repouso.** Parada, esta placa de vídeo baixa a memória de 9001 para 405 MHz e leva perto de 300 ms para acordar. Em 2 de 8 aberturas o KWin levou de 30 a 70 ms por quadro nesse começo, com ou sem vidro, porque é a tela inteira que se move. Nas outras, no máximo um quadro se perdeu. Impedir a placa de dormir resolveria, mas gastaria energia o tempo todo e é um ajuste do sistema, não do Orla.
- Medido só nesta placa (RTX 4060 Ti) e a 60 Hz. A 120 Hz ou mais, os 5 a 13 ms que o KWin costuma levar por quadro com a placa em baixa podem não caber.
- O menu e os painéis ocupam a superfície do monitor inteiro, então mover uma parte pequena redesenha tudo. Aqui isso cabe no tempo de um quadro. Em 4K ou numa placa integrada, pode não caber; o caminho seria separar o fundo do conteúdo em duas superfícies.
- Numa janela do ambiente atual há dois compositores, o do Orla e o do GNOME. Como sessão própria há só um, e isso ainda não foi medido, porque depende da instalação.
