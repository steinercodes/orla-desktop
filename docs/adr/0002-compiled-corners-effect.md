# ADR 0002 — Efeito próprio do KWin em C++ para os cantos do conteúdo

- Estado: aceita pelo proprietário em 2026-12-22
- Data: 2026-12-22
- Origem: SPEC 0006 (limitações 1 e 2) e SPEC 0007 (script reprovado)

## Contexto

O protótipo arredonda o conteúdo da janela dentro da moldura, com raio 11. A API de decoração do KWin só arredonda a janela inteira, e o conteúdo quadrado faz a moldura parecer cortada. Além disso, o KWin 6.8.4 não desenha o que está atrás de uma janela opaca, e as bordas ficavam sem desfoque.

O caminho documentado para terceiros, um efeito em script, foi testado e reprovado. O KWin desenha uma foto da janela em vez da janela ao vivo; refazer a foto a cada quadro custa de 25 a 43% de um núcleo e ainda deixa imagem errada em um caso.

## Alternativas

| Alternativa | Avaliação |
|---|---|
| A. Efeito em C++ pela classe `OffscreenEffect`, dos cabeçalhos instalados pelo KWin | Janela ao vivo; CPU de 8 a 12% nos mesmos testes; preso à versão do KWin |
| B. Efeito em script | Independe da versão do KWin; reprovado em R4 e R6 da SPEC 0007 |
| C. Manter os cantos retos | Sem custo nem risco; diverge do protótipo |
| D. `Item::setBorderRadius` na superfície do conteúdo | Parte interna do KWin, fora da interface de efeitos; não testado |
| E. Alterar o KWin | Proibido pelas decisões do projeto |

## Decisão

Alternativa A, com estes limites:

1. O efeito é um plugin separado. O KWin não é modificado, e nenhum arquivo dele é substituído.
2. Usa somente os cabeçalhos em `/usr/include/kwin`. Não exige `extra-cmake-modules`.
3. A moldura funciona sem ele. As duas partes combinam apenas duas propriedades: `contentRadius`, declarada pela moldura, e `contentRounded`, informada pelo efeito.
4. Só atua em janelas com a moldura do Orla. Aplicativos com moldura própria, tela cheia e superfícies do Orla não mudam.

## Consequências

- **Recompilar a cada versão do KWin.** O KDE não garante compatibilidade binária para efeitos. Um plugin de outra versão é recusado, e a moldura volta aos cantos retos, sem quebrar a sessão (testado).
- O KWin compara só o número da versão. Se o pacote for refeito com o mesmo número, a recusa não ocorre; o empacotamento da Etapa 8 deve recompilar também nesse caso.
- **Um erro grave no efeito derruba o KWin**, porque ele roda dentro do compositor. O código deve continuar pequeno, e cada mudança repete os testes de falha da SPEC 0007.
- Há mais uso da placa de vídeo quando o conteúdo da janela muda.
- O KWin nunca desfoca atrás do retângulo do conteúdo. No espaço entre o arco e o canto, o fundo fica sem desfoque.

## Reversão

Descarregar o efeito. A moldura volta ao aspecto da SPEC 0006 na hora, sem reiniciar a sessão. Rever este ADR se o KWin passar a arredondar o conteúdo pela API de decoração ou a desenhar a janela ao vivo em efeitos de script.

## Fontes

- https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/effect/offscreeneffect.cpp
- https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/effect/animationeffect.cpp
- https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/scene/workspacescene.cpp
- https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/plugins/blur/blur.cpp
