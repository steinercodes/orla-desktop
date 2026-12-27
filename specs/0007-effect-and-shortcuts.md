# SPEC 0007 — Efeito e atalhos

- Estado: validada pelo usuário em 2026-12-22; plano B aprovado no mesmo dia
- Responsável e data: Claude Code; 2026-12-22
- Etapa do roteiro: Etapa 1, prova "Efeito e atalhos"
- Depende de: SPEC 0006 (validada com pendências em R3, R4 e R7)
- ADRs relacionados: ADR 0002 (efeito em C++)

## Problema e objetivo

Na SPEC 0006, o conteúdo quadrado dos aplicativos deixa a moldura com 1,9 px nos cantos inferiores, em vez de cerca de 6,4 px, e ela parece cortada. As bordas de 6 px também ficam sem desfoque.

Provar que um efeito em script, pela API documentada do KWin original, corrige os dois pontos, e que o Orla registra um comando global sem tomar atalhos já usados. Se qualquer um falhar, a sessão continua utilizável.

## Escopo e fora de escopo

- No escopo: um efeito descartável em `tests/window-effect/`; o ajuste do plugin da SPEC 0006 para desfocar a moldura inteira quando o efeito estiver ativo; um programa de prova que registra um atalho global; o levantamento dos conflitos de atalho.
- Fora do escopo: animações, menu de aplicativos, os demais atalhos de `dados/atalhos.json`, encaixes, visão geral, tela de escolha de atalhos, tema escuro e escalas diferentes de 1 (prova "Monitores e escala").

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | O KWin aninhado carrega o efeito a partir da pasta do projeto, sem instalar nada (o texto original também exigia não compilar contra o KWin; mudou com o ADR 0002) | Estado do KWin | Cumprido |
| R2 | Cantos do conteúdo com raio 11 e moldura contínua nos cantos, como na captura `32` | Comparação ampliada dos quatro cantos, incluindo a área do conteúdo | Cumprido |
| R3 | Desfoque na moldura inteira, com diferença média de até 1,5 (de 255) nas bordas e sem fundo nítido | Captura e padrão quadriculado, com janela opaca | Cumprido nas bordas; resta o espaço entre o arco e o canto |
| R4 | Correto em janela ativa, inativa, maximizada, movida e redimensionada, Qt e X11. Aplicativo GTK, tela cheia e superfícies do Orla não mudam | Capturas por estado | Cumprido |
| R5 | Com erro no sombreador, plugin de outra versão do KWin ou efeito descarregado em uso, as janelas continuam visíveis e voltam ao aspecto da SPEC 0006 | Falhas provocadas | Cumprido |
| R6 | Custo registrado: CPU e memória do KWin com 0, 1 e 10 janelas, com e sem o efeito. Memória estável em 100 aberturas | Medição, sem meta inventada | Cumprido |
| R7 | Um programa registra `Meta+K` e recebe o comando com outra janela em foco. O atalho deixa de responder quando ele sai. `Ctrl+K` chega ao aplicativo | Eventos sintéticos | Cumprido; após uma queda, ver Evidências |
| R8 | Atalho já usado é detectado e informado, nunca tomado. Tabela de conflitos entre `dados/atalhos.json` e o KWin 6.8.4 | Teste com `Meta+T` e consulta ao registro do KWin aninhado | Cumprido |
| R9 | `Alt+F4` fecha uma janela X11 sem moldura (pendência do R7 da SPEC 0006) | Evento sintético | Cumprido |
| R10 | Encerramento sem resíduos, GNOME intacto e provas anteriores sem regressão | Mesmas comparações das specs anteriores | Cumprido |

## Referência visual e estados

- Captura `32-app-terminal.jpg` e regra `.sheet` de `design/orla-kit.css`: margem de 6 px, raio 11.
- Medidas da moldura e da sombra: SPEC 0006.

## Arquitetura e capacidades

**Efeito adotado.** Um plugin em C++ (ADR 0002), que usa a classe `OffscreenEffect` do KWin. Ele desenha a janela em uma textura, refeita só quando ela muda, e recorta os cantos com o mesmo sombreador do script.

**Efeito em script (reprovado e removido).** Um pacote de script do KWin, em JavaScript, com um sombreador que recorta os cantos do conteúdo e repete ali a cor da moldura vizinha. Usa funções da documentação pública do KDE: `addFragmentShader`, `ShaderUniform` e `setData` com `WindowForceBlurRole`.

Fatos lidos no código do KWin 6.8.4, a confirmar nos testes:

- Janelas com sombreador deixam de esconder o que está atrás delas. Isso remove a causa das bordas sem desfoque.
- O KWin desliga o desfoque dessas janelas, exceto quando `WindowForceBlurRole` está marcado.
- O efeito precisa ser aplicado depois do desfoque. A ordem é definida nos metadados do pacote.
- Cada janela com o efeito usa uma textura própria do tamanho da janela mais a sombra. O custo é a principal dúvida (R6).

**Por que não o caminho citado antes.** Na validação da SPEC 0006, propus arredondar a superfície por uma parte interna do KWin (`Item::setBorderRadius`). O script dispensa essa exceção, não exige `extra-cmake-modules` e não fica preso à versão exata do KWin.

**Plano B.** Se o script não cumprir R2 a R5, ou se o custo for alto, paro e apresento os números. Um efeito em C++ exige um ADR e nova aprovação. Correção em 2026-12-22: ele não exige instalar `extra-cmake-modules`; um programa vazio compilou e ligou contra o KWin instalado sem esse pacote.

**Moldura.** O plugin da SPEC 0006 desfoca a moldura inteira só com o efeito ativo. Sem ele, mantém o desfoque apenas no título.

**Atalhos.** `KGlobalAccel`, biblioteca não visual do KDE já instalada, em um programa separado do KWin. O registro fica na configuração isolada da sessão.

**Inicializador.** `tools/run-nested.sh` ganha a opção `--global-shortcuts`, com testes. Hoje ele sempre desliga os atalhos globais, e esse continua sendo o padrão.

## Conflitos já conhecidos

Confirmados no KWin 6.8.4 em execução (R8): 15 atalhos. Os demais de `dados/atalhos.json` estão livres.

| Atalho | Orla | KWin |
|---|---|---|
| `Meta+W` | Alternar entre janelas | Visão geral |
| `Meta+T` | Abrir Terminal | Editor de blocos |
| `Meta+G` | Organizar em grade | Grade de áreas de trabalho |
| `Meta+PgUp` e `Meta+PgDown` | Trocar de área de trabalho | Maximizar e minimizar a janela |
| `Meta+` setas | Maximizar, restaurar e encaixar | Encaixes do KWin |
| `Meta+D` | Mostrar a área de trabalho | Mesma função |
| `Meta+=`, `Meta+-` e `Meta+0` | Volume e mudo | Zoom da tela |
| `Alt+Tab` e `Alt+F4` | Alternar e fechar janelas | Mesma função |

A prova só registra os conflitos. Quem fica com cada atalho é decisão da Etapa 4.

## Riscos, segurança e recuperação

- **Custo gráfico:** pode ser alto com muitas janelas ou vídeo. R6 mede; a decisão de adotar fica com você.
- **Falha do efeito:** um erro grave no plugin compilado derruba o KWin. R5 provoca as falhas previsíveis; ver o ADR 0002.
- **Tela cheia:** jogos e vídeos em tela cheia não podem receber o efeito, para não perder desempenho.
- **Atalhos na sessão aninhada:** o GNOME captura primeiro os próprios atalhos. Os testes usam teclas sintéticas enviadas só ao KWin aninhado, e nenhum atalho do GNOME é alterado.
- **Tecla `Meta` sozinha:** `dados/atalhos.json` a prevê para o menu. A prova só registra se o KWin permite.
- Retorno: encerrar a sessão aninhada, remover `tests/window-effect/`, a opção do inicializador e o ajuste do plugin.

## Plano de testes

1. Teste da opção nova do inicializador, escrito antes da mudança.
2. Teste dos cantos incluindo o conteúdo, que deve falhar com a moldura atual e passar com o efeito.
3. Integração no KWin aninhado: estados, tipos de aplicativo, falhas provocadas, atalhos e medição de custo.
4. Imagem ampliada dos cantos ao lado da captura `32`.
5. Repetição das provas 0001 a 0006.

## Evidências e limitações

Medido em 2026-12-22.

**Efeito em C++: aprovado nos testes.** 9 testes de integração, 5 rodadas seguidas sem falha. Sem o efeito, o teste dos cantos falha.

| Diferença média (pior ponto), de 255 | Sem efeito | Com efeito |
|---|---|---|
| Laterais | 3,72 (5,32) | 0,82 (1,46) |
| Borda inferior | 5,01 (14,55) | 1,08 (1,91) |

O recorte dos cantos difere em até 1 px do da captura `32`.

| Janela em mudança | CPU do KWin, sem → com | Placa de vídeo, sem → com |
|---|---|---|
| Terminal rolando, 740 × 460 | 3 a 4% → 10 a 11% | 13 a 18% → 34 a 35% |
| Vídeo a 60 quadros, 640 × 400 | 3 a 4% → 11% | 16 a 20% → 35 a 38% |
| Vídeo a 60 quadros, 1380 × 740 | 8 a 10% → 8 a 12% | 23 a 28% → 31 a 46% |
| Vídeo pequeno sobre 10 janelas | 2 a 4% → 9% | 20 a 22% → 29 a 33% |

CPU em % de um núcleo. O uso da placa inclui o GNOME e varia com a frequência dela; serve para comparar as colunas. Com janelas paradas, o uso de CPU é de até 1%, com ou sem o efeito.

| Janelas paradas | Memória, sem / com | Memória de vídeo, sem / com |
|---|---|---|
| 0 | 409 / 409 MB | 14 / 14 MB |
| 1 | 421 / 421 MB | 16 / 18 MB |
| 10 | 443 / 443 MB | 24 / 38 MB |

Em 100 aberturas com o efeito, a memória ficou entre 443 e 444 MB.

**Limitação dos cantos.** No espaço entre o arco e o canto do conteúdo, de até 8 px, o fundo aparece sem desfoque: diferença média de 4,0, pior ponto de 7,4. O KWin exclui o retângulo do conteúdo do desfoque da moldura, e um efeito não muda isso.

**Não testado:** escalas diferentes de 1 e mais de um monitor (prova "Monitores e escala"), queda provocada dentro do plugin e uso por horas.

**Efeito em script: reprovado (R4 e R6).** O KWin desenha a animação de um script a partir de uma foto da janela, tirada quando a animação começa. Sem refazer a foto, o aplicativo parece congelado: um clique que muda 7.080 pixels não muda nenhum. Refazer a foto a cada atualização resolve quase tudo, mas:

- a janela inativa que é maximizada fica com a foto antiga esticada, e não se corrige (4 de 4 tentativas);
- cada foto custa cerca de 5 ms de CPU e redesenha a tela inteira. São 60 por segundo, uma por quadro, sem repetição a eliminar.

| Uso de CPU do KWin (% de um núcleo) | Sem efeito | Foto parada | Janela viva |
|---|---|---|---|
| Terminal rolando, 740 × 460 | 4 | 9 a 10 | 25 a 32 |
| Vídeo a 60 quadros, 640 × 400 | 4 | 8 | 28 a 43 |
| Vídeo a 60 quadros, 1380 × 740 | 10 a 11 | 10 a 11 | 27 a 41 |

Parado, o custo é zero. A memória não mudou (422 MB com 1 janela; 444 e 445 MB com 11). O script foi removido.

**Atalhos (R7 a R9).** 7 testes de integração, 25 rodadas seguidas sem falha.

- A `Meta` sozinha funciona e não dispara dentro de outra combinação.
- Quando o programa sai normalmente, a tecla volta ao aplicativo em foco. Se ele cair, o KWin continua retendo a tecla sem que ninguém responda, até o programa voltar. O Orla precisará reiniciar sozinho após uma queda.
- Sem `--global-shortcuts`, o KWin aceita o registro, mas o programa não tem como saber que os atalhos estão desligados.

**Correção em teste anterior.** `tests/support/nested_session.py` às vezes confundia a verificação do inicializador com a sessão, em cerca de 1 a cada 130 partidas. Corrigido.

Fontes consultadas:

- https://develop.kde.org/docs/plasma/kwin/
- https://develop.kde.org/docs/plasma/kwin/api/
- https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/scripting/scriptedeffect.cpp
- https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/effect/animationeffect.cpp
- https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/effect/offscreeneffect.cpp
- https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/plugins/blur/blur.cpp
- https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/useractions.cpp
