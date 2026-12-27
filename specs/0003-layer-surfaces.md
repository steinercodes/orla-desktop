# SPEC 0003 — Superfícies do shell com LayerShellQt

- Estado: validada pelo proprietário em 2026-12-22, com base nos testes automáticos
- Responsável e data: Claude Code; 2026-12-22
- Etapa do roteiro: Etapa 1, prova "Superfícies via LayerShellQt"
- Depende de: SPEC 0002 (validada)
- ADRs relacionados: nenhum; o resultado de R5 pode exigir um

## Problema e objetivo

Provar que o LayerShellQt instalado posiciona fundo, três ilhas e dock no KWin aninhado com a geometria do estilo Ilhas, reserva a área útil correta e não rouba cliques nem teclado das janelas.

## Escopo e fora de escopo

- No escopo: programa descartável em `tests/layer-surfaces/`, com retângulos simples nas posições reais, um painel de teste com campo de texto e a medição pelo KWin.
- Fora do escopo: visual final, vidro, ícones, conteúdo real, outros cinco estilos, dock auto-ocultável, várias saídas, decoração e lista de janelas.

## Requisitos e critérios de aceite

Geometria para 1440 × 900, escala 1, estilo Ilhas (`O.L()` em `design/orla-janelas.js`, `.strip` e `.isl` em `design/orla-kit.css`, captura `03`).

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Compila, passa no lint e nos testes sem nova dependência no sistema | Logs | Verificado, com um aviso conhecido do CMake |
| R2 | O fundo cobre a tela inteira e fica atrás de todas as janelas | Medição no KWin e confirmação do proprietário | Verificado por medição; aceito pelo proprietário |
| R3 | Ilhas em y = 7 com 36 de altura e 8 de margem lateral; dock centralizada, 66 de altura, a 10 da borda inferior | Medição no KWin e comparação de posição com a captura `03` | Verificado |
| R4 | Cliques entre as ilhas e ao lado da dock chegam à janela de baixo; cliques nas ilhas e na dock, não | Confirmação do proprietário com o programa da SPEC 0002 | Verificado com eventos sintéticos; aceito pelo proprietário |
| R5 | Janela maximizada ocupa x = 8, y = 51, 1424 × 763, como no protótipo | Medição no KWin | Verificado |
| R6 | Clicar na barra ou na dock não tira o foco de digitação da janela; o painel recebe o teclado ao abrir e o devolve ao fechar com Esc | Confirmação do proprietário | Verificado com eventos sintéticos; aceito pelo proprietário |
| R7 | Em 1280 × 800, ilhas, dock e área útil se recalculam | Medição no KWin | Verificado |
| R8 | Encerramento sem resíduos e GNOME intacto | Mesma comparação das specs anteriores | Verificado |

## Referência visual e estados

Só posições e tamanhos são comparados. Cores e conteúdo são provisórios.

## Arquitetura e capacidades

- LayerShellQt 6.8.4 e `zwlr_layer_shell_v1` v5, já presentes; exige apenas Qt Gui, sem `extra-cmake-modules`.
- `LayerShellQt::Shell::useLayerShell()`, citado em `docs/arquitetura.md`, está obsoleto na versão instalada ("not needed since Qt 6.5"). A prova usa só `LayerShellQt::Window`.
- Barra: uma única superfície no topo, com região de entrada recortada nas três ilhas. Três superfícies separadas ficam como alternativa se o recorte falhar.
- Margem de 8 px da janela maximizada: o KWin não tem esse espaço por padrão. Solução comprovada: somá-lo às zonas exclusivas (topo 51, base 86) e usar duas superfícies laterais invisíveis de 8 px, sem entrada. Elas ficam em `LayerBottom`, organizada depois de `LayerTop`, para não deslocar a barra.
- Proteção de início: a mesma regra da SPEC 0002.

## Riscos, segurança e recuperação

- Se a hipótese da margem falhar, registrar o resultado e apresentar alternativas ao proprietário, sem alterar o design nem o KWin.
- As superfícies existem só dentro do KWin aninhado. O Mutter não oferece `zwlr_layer_shell_v1`, portanto não há como aparecerem no GNOME.
- Retorno: encerrar o processo e remover `tests/layer-surfaces/`.

## Plano de testes

1. Qt Test do cálculo de posições contra os valores do protótipo, em 1440 × 900 e 1280 × 800.
2. Integração real: geometria lida do KWin pelo barramento privado, com janela normal e maximizada.
3. Roteiro manual do proprietário para R2, R4 e R6.

## Evidências e limitações

Execução em 2026-12-22, no mesmo ambiente das specs 0001 e 0002. Geometria lida do próprio KWin por script no barramento privado (x, y, largura × altura).

| Item | 1440 × 900 | 1280 × 800 |
|---|---|---|
| Fundo | 0, 0, 1440 × 900 | 0, 0, 1280 × 800 |
| Superfície da barra | 0, 0, 1440 × 43 | 0, 0, 1280 × 43 |
| Dock | 428, 824, 584 × 66 | 348, 724, 584 × 66 |
| Reservas laterais | 0 e 1432, 51, 8 × 763 | 0 e 1272, 51, 8 × 663 |
| Janela maximizada | 8, 51, 1424 × 763 | 8, 51, 1264 × 663 |

As ilhas foram conferidas nas capturas da sessão aninhada e no teste de posições; o KWin só conhece a superfície inteira da barra.

Sequência de cliques e teclas em sessão limpa, com uma captura por passo:

| Passo | Resultado |
|---|---|
| Clique entre as ilhas, com o botão do programa embaixo | Programa 0 → 1; barra inalterada |
| Clique na ilha do meio, com o botão do programa embaixo | Barra 2 → 3; programa inalterado |
| Clique entre as ilhas, sem janela embaixo | Fundo 0 → 1; barra inalterada |
| Clique ao lado da dock, com o botão do programa embaixo | Programa 1 → 2 |
| Clique na dock, com o botão do programa embaixo | Dock 0 → 1; programa inalterado |
| Digitar "a", clicar na dock, digitar "b" | Programa com "ab" |
| Abrir o painel e digitar "c" | Painel com "c"; programa inalterado |
| Esc e digitar "d" | Painel fechado; programa com "abd" |

Verificações: compilação sem avisos do compilador, `qmllint` e `clang-tidy` limpos, `ctest` 3 de 3 em 20 repetições, testes da SPEC 0002 e do inicializador passando, referências intactas. Nenhum processo, socket ou coredump restante; GNOME sem diferenças.

### Descobertas

1. **Segurança:** no KWin 6.8.4, um processo sem autorização, iniciado fora da sessão aninhada pelo mesmo usuário, conseguiu enviar cliques e teclas (`org_kde_kwin_fake_input`), capturar a tela (`org.kde.KWin.ScreenShot2`) e executar scripts do KWin. Isso confirma na prática a ressalva 1 da SPEC 0001. `docs/arquitetura.md` supõe que o compositor restringe essas interfaces. Precisa de investigação e decisão antes da prova "Janelas reais" e de qualquer sessão real.
2. **Superfícies na lista de janelas:** o KWin informa as superfícies de camada como `normalWindow = true`, com `skipTaskbar = true`. A futura lista de janelas deve filtrar por isso.
3. **Teclado do painel:** `KeyboardInteractivityOnDemand` bastou para receber o foco ao abrir e devolvê-lo ao fechar.

### Limitações

- Uma primeira sequência foi descartada, porque o proprietário usava a janela ao mesmo tempo. Só valem os resultados da sessão limpa.
- O CMake avisa que o plugin `LayerShellQtQml` não será vinculado estaticamente. O plugin é dinâmico e carregou normalmente; o aviso vem dos metadados do pacote e não foi ocultado.
- As sessões de medição foram encerradas por sinal ao programa, com código 255 e a mensagem `Session process has crashed`, efeito esperado desse encerramento.
- Não testado: várias saídas, escala diferente de 1, dock auto-ocultável, outros estilos e larguras de ilha variáveis.
