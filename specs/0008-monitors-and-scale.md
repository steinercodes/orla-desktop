# SPEC 0008 — Monitores e escala

- Estado: validada pelo usuário em 2026-12-22; aprovada no mesmo dia
- Responsável e data: Claude Code; 2026-12-22
- Etapa do roteiro: Etapa 1, prova "Monitores e escala"
- Depende de: SPECs 0003, 0005, 0006 e 0007 (validadas)
- ADRs relacionados: nenhum novo previsto

## Problema e objetivo

Todas as provas até aqui usaram um monitor, em 1440 × 900 e escala 1. `docs/arquitetura.md` exige barra em todos os monitores, dock no principal, papel de parede por saída e escala fracionária.

Provar que as superfícies, a moldura e o efeito do Orla acompanham mudanças de monitor, de principal, de resolução e de escala, e que nenhuma janela fica inacessível.

## Escopo e fora de escopo

- No escopo: um programa de prova em `tests/monitors-scale/`, que reaproveita as superfícies da SPEC 0005; três opções no inicializador; correções na moldura e no efeito, se a escala revelar defeitos.
- Fora do escopo: tela de Configurações de monitores e o retorno automático dela (Etapa 5), espelhamento, HDR, rotação, suspensão, outros estilos além de Ilhas, tema escuro e monitores físicos.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | `tools/run-nested.sh` abre de 1 a 3 monitores simulados e oferece um modo sem janela visível. O padrão atual não muda | Testes do inicializador, escritos antes | Atendido |
| R2 | Com 2 monitores: papel de parede e barra em cada um, dock só no principal, cada superfície na posição da SPEC 0003 | Geometria informada pelo KWin e captura | Atendido |
| R3 | Ao trocar o principal em uso, a dock muda de monitor, continua única e a área útil dos dois é recalculada | Troca repetida e janela maximizada em cada monitor | Atendido |
| R4 | Ao remover um monitor, inclusive o principal, as janelas dele passam ao outro com a barra de título alcançável. Vale para janela normal, maximizada, minimizada e em tela cheia, Qt e X11 | Posição de cada janela no KWin | Atendido; em janela, com teste manual |
| R5 | Ao devolver o monitor, barra e papel de parede voltam, sem duplicar. Memória estável e nenhuma queda em 20 ciclos | Repetição e medição | Atendido sem janela |
| R6 | Escalas de 100, 125, 150 e 200%, trocadas em uso e diferentes em cada monitor: mesma geometria lógica e texto desenhado na resolução real, sem ampliação | Geometria, tamanho das imagens entregues ao KWin e capturas | Atendido |
| R7 | Moldura, cantos e vidro corretos nessas escalas: sem fundo nítido nas bordas e sem falhas entre conteúdo e moldura | Capturas ampliadas e padrão quadriculado | Atendido após correções |
| R8 | Em 1280 × 800, 1920 × 1080, 2560 × 1080, 2560 × 1440 e 3840 × 2160: ilhas e dock não se sobrepõem, ficam dentro da tela e o papel de parede não deforma | Geometria e capturas | Atendido |
| R9 | Registrado: nitidez de aplicativo X11 em escala fracionária e custo do KWin em 4K, com e sem o efeito | Captura e medição, sem meta inventada | Registrado |
| R10 | Encerramento sem resíduos, GNOME e o monitor real sem alteração, provas anteriores sem regressão | Mesmas comparações das specs anteriores | Atendido |

## Referência visual e estados

- Escala 1 em 1440 × 900: capturas aprovadas, com os mesmos limites das SPECs 0005 a 0007.
- Outras resoluções e escalas não têm captura aprovada. A referência é a regra de medidas `O.L()` em `design/orla-janelas.js`, em pixels lógicos.
- O protótipo usa um arranjo próprio abaixo de 760 px lógicos de largura, como 1280 × 800 a 200%. A prova só registra esse caso.

## Arquitetura e capacidades

Fatos lidos no código do KWin 6.8.4. Os do modo sem janela foram confirmados nos testes; em janela, foram confirmados os vários monitores, a troca do principal e a recusa a desativar:

| Capacidade | KWin em janela | KWin sem janela (`--virtual`) |
|---|---|---|
| Vários monitores | Sim, uma janela para cada | Sim |
| Remover monitor em uso | Só fechando a janela dele à mão; ignora o pedido de desativar | Sim, desativando-o |
| Trocar o principal | Sim | Sim |
| Trocar a escala | **Não**: ignora o pedido e copia a escala do GNOME | Sim |
| Trocar a resolução | Redimensionando a janela | Sim |

Por isso são necessários os dois modos: em janela, para você ver e experimentar; sem janela, para escala e resolução. O segundo desenha só na memória. Não usa o monitor real, não abre sessão de vídeo e não lê teclado nem mouse.

**Superfícies.** O KWin fecha as superfícies do monitor removido. O programa cria um conjunto por monitor, a partir da lista do Qt, e destrói o conjunto quando o monitor sai.

**Monitor principal.** O Wayland comum não o informa, e o Qt mantém o primeiro que conheceu. A prova usa a biblioteca `libkscreen` (LGPL-2.0-or-later), não visual, já instalada no sistema e útil depois na tela de Configurações. A alternativa é o protocolo `kde_output_order_v1`, mais direto, que exigiria instalar `plasma-wayland-protocols`.

**Mudanças nos testes.** O utilitário `kscreen-doctor`, já instalado, altera os monitores simulados. Ele só recebe o endereço da sessão aninhada, e o teste se recusa a rodar fora dela.

**Inicializador.** Três opções, desligadas por padrão:

- `--outputs N`: número de monitores, de 1 a 3.
- `--virtual`: modo sem janela. Exige `--client`, para que a sessão termine com ele e não fique esquecida.
- `--scale N`: escala inicial, aceita só com `--virtual`.

## Riscos, segurança e recuperação

- **Sessão invisível esquecida:** a exigência de `--client` e a conferência final de processos evitam isso.
- **Alterar o monitor real por engano:** o GNOME não oferece a interface que o `kscreen-doctor` usa com o KWin. O teste confere o endereço antes de cada chamada e compara a configuração do GNOME antes e depois.
- **O modo sem janela pode não funcionar com a placa NVIDIA:** nesse caso, R6 a R9 ficam pendentes. Apresento o motivo e as alternativas.
- **Limite da prova:** monitores simulados não reproduzem cabo, EDID, taxa de atualização nem suspensão. Isso fica para a Etapa 6, em ambiente dedicado.
- Retorno: encerrar a sessão, remover `tests/monitors-scale/` e as três opções.

## Plano de testes

1. Testes das opções do inicializador, antes da mudança.
2. Unidade: escolha do conjunto de superfícies por monitor e do principal, com lista de monitores de teste.
3. Integração em janela, com 2 monitores: R2 e R3.
4. Integração sem janela: R2 a R8. Medição à parte: R9.
5. Demonstração com dois monitores em janela, para você fechar um e ver as janelas mudarem de lugar.
6. Repetição das provas 0001 a 0007.

## Evidências e limitações

Medido em 2026-12-22. São 9 testes de integração, em 5 rodadas seguidas sem falha, e 19 testes do inicializador. As provas 0001 a 0007 passam sem regressão: a 100%, as diferenças para as capturas são idênticas às validadas.

**Monitores (R2 a R5).**

- A dock acompanha o principal em 6 trocas seguidas, e a janela maximizada de cada monitor se ajusta.
- Janelas normais, no canto, maximizadas, em tela cheia e minimizadas, Qt e X11, passam ao outro monitor com a barra de título alcançável. Quando o monitor volta, o KWin as devolve ao lugar de origem.
- Teste manual em janela: o usuário fechou um dos dois monitores. As três janelas, duas Qt e uma X11, ficaram no outro com a barra de título na área útil, e a dock continuou única.
- Em 120 ciclos de remoção e retorno, a memória do programa subiu de 337 para 395 MB nos 10 primeiros e depois 8 MB nos outros 110. A do KWin variou 7 MB no total.

**Escalas (R6 e R7).** A escala mudou três coisas que a 100% não apareciam, todas corrigidas com teste antes:

| Defeito | Correção |
|---|---|
| A 125%, a curva do conteúdo ficava deslocada meio pixel, para lados opostos em cada canto | O efeito arredonda a posição como o KWin |
| A 125% e 150%, a linha fina ao redor do conteúdo se partia em dois tons e seguia reta no canto | A moldura desenha linhas com número inteiro de pixels reais, como os navegadores: 1 até 150%, 2 a 200% |
| Acima de 100%, o desfoque escapava da curva das ilhas e da dock | A região só inclui pixels lógicos inteiramente dentro da curva |

O texto é desenhado na resolução real: a 150%, uma janela de 640 × 400 entrega ao KWin uma imagem de 960 × 600.

**Resoluções (R8).** Na captura, início e fim de cada ilha e da dock coincidem com o esperado, sem diferença de pixel, nas cinco resoluções. Um quadrado no papel de parede continua quadrado e centralizado.

**X11 em escala fracionária (R9).** O Alacritty em X11 saiu tão nítido e do mesmo tamanho que em Wayland, a 150%. Pelo código do KWin, um programa X11 que não conheça escala ficará nítido, porém pequeno; não testei um.

**Custo (R9).** Vídeo a 60 quadros, 1280 × 720, com 5 janelas paradas, sem janela visível:

| Monitor | CPU do KWin, sem efeito | CPU do KWin, com efeito |
|---|---|---|
| 1440 × 900, 100% | 5,5% | 12 a 13% |
| 3840 × 2160, 100% | 5 a 6% | 12 a 20% |
| 3840 × 2160, 150% | 8% | 14% |

CPU em % de um núcleo. Tudo parado, até 1%. O uso da placa inclui o GNOME e oscilou de 18 a 48% com o efeito e de 13 a 44% sem ele, sem diferença clara.

**Descobertas para as próximas etapas.**

- A tela escolhida pelo Qt (`QWindow::setScreen`) se perde antes de a superfície ser criada. É preciso usar a propriedade `screen` do LayerShellQt.
- O KWin numera os monitores novos a partir de 0, e a `libkscreen` lê 0 como desativado. O Orla calcula o principal pela menor prioridade.
- Desativar e reativar um monitor por comando deixa o outro como principal. Pelo código do KWin, reconectar o cabo recupera a configuração guardada; confirmar com monitores físicos.
- As superfícies de um monitor removido ficam retidas dentro do KWin até algum monitor voltar. São duas por remoção, invisíveis, e não acumulam.
- O `qmlcachegen` do Qt 6.12.1 cai (falha de segmentação) com `(objeto as Tipo).close()` em um `Instantiator` aninhado. A prova evita essa construção.

**Não testado:**

- monitores físicos, cabo, EDID, taxa de atualização e suspensão (Etapa 6);
- 1280 × 800 a 200%, que dá 640 px lógicos: o protótipo usa ali outro arranjo, a construir com a barra e a dock reais;
- contorno das ilhas e da dock em escala fracionária: 1 px lógico ainda se divide entre dois pixels reais. Aplicar a mesma regra da moldura na Etapa 2.

Fontes consultadas:

- https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/backends/wayland/wayland_output.cpp
- https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/backends/wayland/wayland_backend.cpp
- https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/backends/virtual/virtual_output.cpp
- https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/layershellv1window.cpp
- https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/workspace.cpp
