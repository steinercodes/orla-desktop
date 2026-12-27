# SPEC 0005 — Vidro

- Estado: validada pelo proprietário em 2026-12-22
- Responsável e data: Claude Code; 2026-12-22
- Etapa do roteiro: Etapa 1, prova "Vidro"
- Depende de: SPEC 0003 (validada)
- ADRs relacionados: nenhum; o resultado pode exigir um sobre a intensidade global

## Problema e objetivo

Provar que ilhas e dock recebem desfoque real do KWin, só dentro do próprio contorno, com aparência próxima da captura `18`, e que ficam sólidas sempre que o desfoque não puder ou não dever ser usado.

## Escopo e fora de escopo

- No escopo: programa descartável em `tests/glass/`, com o papel de parede original, três ilhas, dock e um painel que abre e fecha; calibração da intensidade.
- Fora do escopo: ícones e conteúdo, sombras finais, vidro na decoração das janelas, tela de bloqueio, outros cinco estilos e XWayland.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Compila, passa no lint e nos testes | Logs | Verificado, com o aviso já conhecido do CMake sobre o LayerShellQt |
| R2 | O vidro só é usado quando o KWin anuncia a capacidade de desfoque | Qt Test e sessão real | Verificado |
| R3 | O desfoque fica dentro do contorno: nada entre as ilhas, ao lado da dock ou fora dos cantos de raio 13 e 22 | Captura da sessão aninhada e comparação com a mesma cena sem desfoque | Verificado; recorte igual ao contorno, pixel a pixel |
| R4 | A intensidade 62 fica o mais próxima possível da captura `18` | Diferença de cor em áreas livres das ilhas e da dock, para cada intensidade do KWin; aceite visual do proprietário | Verificado por medição; aprovado pelo proprietário |
| R5 | Intensidade 0, economia e alto contraste deixam as superfícies sólidas, sem pedir desfoque | Captura e Qt Test | Verificado |
| R6 | Se o efeito for desligado com o programa aberto, as superfícies ficam sólidas; se voltar, o vidro volta | Efeito descarregado e recarregado no KWin aninhado; tempo medido | Verificado; sólido em cerca de 100 ms, vidro de volta em menos de 10 ms |
| R7 | 100 aberturas e fechamentos do painel, com destruição da superfície, sem erro de protocolo | Teste automático | Verificado; 50 destruições da janela e 50 ocultações |
| R8 | Consumo em repouso registrado com e sem vidro, sem meta numérica | CPU do KWin aninhado e do programa | Registrado |
| R9 | Encerramento sem resíduos e GNOME intacto | Mesma comparação das specs anteriores | Verificado |

## Referência visual e estados

- Captura `18-estilo-ilhas.jpg`, em 1440 × 900, tema claro. No protótipo, vidro 62 equivale a 25 px de desfoque, saturação 1,5 e opacidade 0,715 (`apply()` em `design/orla-core.js` e `.glass` em `design/orla-kit.css`).
- Os valores vêm de `qml/Orla/Theme.qml`, sem alterá-lo. Divergência encontrada será registrada para a Etapa 2.

## Arquitetura e capacidades

- Desfoque por `KWindowEffects::enableBlurBehind` (KWindowSystem 6.33, já instalado), que usa `ext-background-effect-v1` e cuida da ordem de destruição dos objetos.
- Essa biblioteca informa se há desfoque, mas não avisa quando isso muda, e a interface D-Bus de efeitos do KWin não tem sinal para isso. Para reagir sem consultas periódicas, a prova escuta a capacidade no próprio protocolo. O código é gerado do XML do pacote `wayland-protocols` (1.50-1, MIT, 1 MB, sem dependências), necessário só para compilar e instalado pelo proprietário em 2026-12-22.
- No KWin 6.8.4, intensidade (1 a 15, padrão 15) e saturação (padrão 150) são globais. O controle "Vidro" do Orla também é único, então pode ser mapeado para a intensidade global.
- A calibração altera só a configuração isolada da sessão aninhada.

## Riscos, segurança e recuperação

- **Intensidade única:** o protótipo usa desfoques diferentes no lançador (14 px) e no bloqueio (24 px). O KWin não permite variar por superfície; a solução fica para decisão posterior.
- **Aplicativos externos** que pedirem desfoque usarão a mesma intensidade.
- **Cantos:** o recorte enviado é formado por retângulos; pode aparecer serrilhado no contorno. O R3 mede isso.
- **Atraso:** o KWin espera 100 ms antes de avisar que o desfoque acabou. Nesse intervalo a superfície pode ficar translúcida sem desfoque.
- Retorno: encerrar a sessão aninhada e remover `tests/glass/`.

## Plano de testes

1. Qt Test da regra vidro/sólido e do cálculo dos recortes arredondados.
2. Integração automática no KWin aninhado: recorte, estados, perda e retorno do efeito, 100 ciclos.
3. Calibração da intensidade e imagem lado a lado com a captura `18`.

## Evidências e limitações

Executado em 2026-12-22, com KWin 6.8.4 em 1440 × 900.

| Verificação | Resultado |
|---|---|
| Compilação limpa, `qmllint` e `clang-tidy` | Sem avisos no código da prova |
| Qt Test e recusa fora da sessão aninhada | 3 de 3; 20 repetições |
| Integração | 7 de 7; 3 execuções com o código final |
| Recorte do desfoque, medido sobre um xadrez de 1 px | Nenhum pixel fora das ilhas, da dock ou do painel; nenhum faltando |
| Diferença para a captura `18` (tema claro) | Média 0,90 e máxima 2,08, em 255 |
| Diferença para a captura `17` (tema escuro) | Média 0,74 e máxima 2,22, em 255 |
| CPU em repouso, com e sem vidro | No máximo 0,2% de um núcleo em todas as medições |
| GNOME antes e depois | Idêntico; sem processo, coredump ou pasta de sessão restante |

A diferença de cor é a média por bloco de 12 px, em faixas livres de ícones e texto das ilhas e da dock.

### Calibração

| Intensidade do KWin | 1 | 3 | 5 | 6 e 7 | **8** | 9 | 10 | 12 | 15 (padrão) |
|---|---|---|---|---|---|---|---|---|---|
| Diferença média | 1,95 | 1,61 | 1,23 | 1,01 | **0,90** | 0,93 | 1,04 | 1,48 | 2,03 |

Valores para o vidro 62: `BlurStrength=8`, `NoiseStrength=0` e saturação padrão (150).

### Como reproduzir

Na raiz do projeto, com `tests/glass` compilado:

- Testes: `python3 tests/glass/integration/test_glass.py`
- Uso manual: acrescentar `--open`; termina ao fechar a janela do KWin.
- Calibração e imagem lado a lado: `python3 tests/glass/integration/calibrate.py PASTA_DE_SAIDA`

### Descobertas

1. **Ruído do KWin:** por padrão, o KWin soma ao vidro um ruído aleatório, que muda a cada carga do efeito. O protótipo não tem ruído. Desligá-lo aproximou o resultado da captura (de 1,32 para 0,90) e tornou as imagens repetíveis. Pode deixar faixas visíveis em degradês suaves; não apareceram nestes papéis de parede.
2. **Defeito em `qml/Orla/Theme.qml:57`, a corrigir na Etapa 2:** `Theme.onAccent` é sempre preto. O QML lê o nome como tratador do sinal de `accent`; o `qmllint` avisa. Texto sobre a cor de destaque sai errado. A correção é renomear a propriedade. A prova contorna o problema só no próprio painel, sem alterar o `Theme`.
3. O `qmllint` também avisa que `Theme` não estaria declarado como singleton no `qmldir`, embora esteja; a conferir na Etapa 2.
4. Uma lista vazia de recortes significa "janela inteira" para a biblioteca de desfoque. A prova desliga o efeito nesse caso.

### Limitações

- Quando o KWin perde o efeito, a superfície fica cerca de 100 ms translúcida sem desfoque, até o KWin avisar.
- Só o valor 62 foi calibrado. A relação entre os outros valores do controle "Vidro" e a intensidade do KWin fica para a Etapa 2.
- Lançador (14 px) e bloqueio (24 px) continuam sem equivalente, porque a intensidade é global.
- O consumo foi medido só em repouso, e só CPU. Com janelas em movimento atrás do vidro, fica para a etapa de desempenho.
- Escalas HiDPI e outras resoluções não foram testadas.

Fontes consultadas:

- https://github.com/KDE/kwindowsystem/blob/v6.33.0/src/platforms/wayland/windoweffects.cpp
- https://github.com/KDE/kwin/blob/v6.8.4/src/plugins/blur/blur.cpp
- https://github.com/KDE/kwin/blob/v6.8.4/src/plugins/blur/blur.kcfg
- https://github.com/KDE/kwin/blob/v6.8.4/src/wayland/backgroundeffect_v1.cpp
