# SPEC 0006 — Decoração de janelas

- Estado: validada em 2026-12-22, com pendências em R3, R4 e R7. Aprovada em 2026-12-22
- Responsável e data: Claude Code; 2026-12-22
- Etapa do roteiro: Etapa 1, prova "Decoração"
- Depende de: SPEC 0004 e SPEC 0005 (validadas)
- ADRs relacionados: nenhum. Os cantos do conteúdo e o desfoque das bordas seguem na SPEC 0007

## Problema e objetivo

Provar que um plugin próprio do KDecoration3 desenha a moldura do Orla em janelas externas no KWin original, que janelas com decoração própria não são alteradas e que uma falha do plugin não deixa as janelas sem controle.

## Escopo e fora de escopo

- No escopo: plugin descartável em `tests/window-decoration/`, com a moldura do estilo Ilhas (título de 42 px, ícone, três botões em cápsula, raio 16, vidro e sombra), em tema claro; janelas Qt, GTK e X11 reais.
- Fora do escopo: os outros dois desenhos de botões, botões à esquerda, título centralizado, tema escuro, menu da janela, dicas, animações, fonte Onest e janelas dos aplicativos do Orla.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Compila, passa no lint e nos testes sem instalar nada no sistema | Logs | Cumprido |
| R2 | O KWin aninhado carrega o plugin a partir da pasta do projeto | Efeito visível e estado do KWin | Cumprido |
| R3 | Título de 42 px, moldura de 6 px, botões e raio 16 nas medidas do protótipo | Captura comparada com `32` | Em parte: moldura cortada nos cantos inferiores |
| R4 | Vidro só na moldura, nunca atrás do conteúdo; janela inativa quase opaca (0,97); cantos do conteúdo registrados | Captura e medição | Em parte: bordas de 6 px sem desfoque no KWin 6.8 |
| R5 | Minimizar, maximizar, restaurar e fechar pelos botões; arrastar pelo título; clique duplo maximiza | Eventos sintéticos e estado do KWin | Cumprido |
| R6 | Aplicativo Qt e aplicativo X11 recebem a moldura; aplicativo GTK mantém a dele, sem moldura dupla | Janelas reais: programa da SPEC 0002, Alacritty em X11 e editor de texto do GNOME | Cumprido |
| R7 | Plugin ausente ou que recusa iniciar: as janelas continuam com algum controle de fechar, e o KWin segue funcionando | Configurações com falha provocada | Em parte: janela X11 fica sem botões se o plugin recusar iniciar |
| R8 | 100 aberturas e fechamentos e 20 trocas de configuração sem erro | Teste automático | Cumprido |
| R9 | Encerramento sem resíduos, inclusive do Xwayland, e GNOME intacto | Mesma comparação das specs anteriores | Cumprido |

## Referência visual e estados

- Captura `32-app-terminal.jpg`, em 1440 × 900. O conteúdo do terminal é fictício; só a moldura serve de meta.
- Medidas de `.win`, `.wh`, `.wt`, `.caps` e `.sheet` em `design/orla-kit.css`; desenhos dos botões em `qml/Orla/IconPaths.qml`.
- Estados: ativa, inativa, maximizada, botão em repouso, hover e pressionado.

## Arquitetura e capacidades

- `KDecoration3` 6.8.4 e `KCoreAddons` 6.33, já instalados com os arquivos de desenvolvimento. A API oferece raio, contorno, sombra, bordas e região de desfoque.
- O plugin roda dentro do KWin e desenha com QPainter, sem acesso ao `Theme.qml`. Na prova, as medidas são constantes com a origem anotada; uma fonte única para QML e C++ fica para a Etapa 2.
- O KWin escolhe o plugin em `kwinrc`, só na configuração isolada da sessão aninhada.
- `tools/run-nested.sh` ganha duas opções, com testes: `--plugin-path`, limitada a pastas do projeto, e `--xwayland`. Sem elas, o comportamento atual não muda.

## Riscos, segurança e recuperação

- **Sem isolamento:** o plugin roda no processo do KWin. Não encontrei no código lido proteção contra uma quebra; ela derrubaria a sessão. Nesta prova, isso só atingiria o KWin aninhado. A recuperação na sessão real precisa ser definida antes da Etapa 6.
- **Plugin ausente:** o KWin tenta o Breeze e depois o Aurorae. Sem nenhum, pede que os aplicativos desenhem a própria moldura.
- **Cantos do conteúdo:** no protótipo, o conteúdo dentro da moldura tem raio 11. Em aplicativos externos, os cantos internos devem ficar retos, porque o plugin só controla a moldura. R4 registra isso para decisão.
- **Compatibilidade:** o plugin depende da versão do KDecoration3 e precisa ser recompilado a cada atualização relevante.
- **Plugin fora do sistema:** o KWin instalado tem privilégio de prioridade, e programas assim podem ignorar variáveis de ambiente. O Qt instalado lê `QT_PLUGIN_PATH` sem essa restrição, então a pasta do projeto deve funcionar; R2 confirma. Se não funcionar, paro e trago alternativas; não instalo o plugin no sistema.
- **Xwayland:** abre um servidor X temporário, separado do usado pelo GNOME.
- Retorno: encerrar a sessão aninhada, remover `tests/window-decoration/` e as duas opções do inicializador.

## Plano de testes

1. Qt Test da geometria e da escolha de cores por estado.
2. Testes das duas opções novas do inicializador, escritos antes da mudança.
3. Integração no KWin aninhado: carregamento, medidas, botões, tipos de aplicativo, falhas e repetições.
4. Imagem lado a lado com a captura `32`.

## Evidências e limitações

Execução em 2026-12-22, KWin 6.8.4 aninhado em GNOME/Mutter 51.2, 1440 × 900, escala 1.

```
cd tests/window-decoration && cmake --preset dev && cmake --build --preset dev && ctest --preset dev
python3 tests/window-decoration/integration/test_decoration.py            # cerca de 1 minuto
python3 tests/window-decoration/integration/test_decoration.py --open     # uso manual
python3 tests/window-decoration/integration/test_decoration.py --compare ARQUIVO.png
```

| ID | Resultado |
|---|---|
| R1 | 3 de 3 testes unitários, avisos tratados como erro, inicializador com 14 de 14. No clang-tidy restam só avisos de código gerado pelo Qt e de posse por objeto pai |
| R2 | O KWin carrega o plugin de `build/dev/plugins`, por `QT_PLUGIN_PATH`. Nada foi instalado no sistema |
| R3 | Conteúdo em 296,205 com 728 × 412, igual à captura. Diferença média de cor, de 255: título 1,08; botões 1,69; cantos externos 1,38; sombra 0,89. A medida dos cantos inferiores exclui a área do conteúdo; ver limitação 2 |
| R4 | Ativa com vidro, inativa a 0,97, sólida com vidro 0 ou sem desfoque. Conteúdo intacto. Ver limitações 1 e 2 |
| R5 | Minimizar, maximizar, restaurar, fechar, arrastar e clique duplo conferidos no estado do KWin. Fechar pelo botão: 696 de 696 vezes no Alacritty |
| R6 | Cliente Qt e Alacritty em X11 com título de 42 px; editor de texto do GNOME só com a própria moldura |
| R7 | Plugin ausente com o KWin em uso: a moldura atual continua. Ausente na escolha inicial: entra o Breeze. Recusando iniciar: ver limitação 3 |
| R8 | 100 janelas e 20 trocas de configuração sem erro. Em 400 janelas, a memória do KWin para em 442 MB, igual ao Breeze |
| R9 | Sem processos, sockets, servidores X ou pastas restantes, e sem coredumps |

A suíte de integração passou 3 de 3 vezes na versão final, junto com as das SPECs 0004 e 0005. Na comparação do GNOME, a única diferença foi o último painel aberto nas Configurações do GNOME, que os testes não abrem.

### Limitações

1. **Bordas laterais e inferior sem desfoque.** O KWin 6.8 não desenha o que está atrás de um conteúdo opaco, e o desfoque da moldura em volta dele lê essa área vazia. O fundo nítido vaza ou a moldura escurece. A causa foi confirmada: com a janela a 99,5% de opacidade, a diferença cai para menos de 1 em toda a moldura. Por isso o plugin desfoca só a faixa do título, que fica correta. As bordas de 6 px mantêm a cor translúcida aprovada, mas mostram o fundo nítido (diferença média 4,9, até 14,6). O código em desenvolvimento do KWin já muda a ordem desse cálculo; isso foi lido, não testado. Reavaliar na próxima versão do KWin.
2. **Cantos internos retos; moldura cortada nos cantos inferiores.** Apontado pelo usuário na validação. O protótipo arredonda o conteúdo com raio 11, e a moldura fica com cerca de 6,4 px no canto. Com o conteúdo quadrado, sobra 1,9 px, e ela parece cortada. A API de decoração só arredonda a janela inteira. Caminho candidato, não testado: um efeito próprio do KWin que arredonde só a superfície do conteúdo (`Item::setBorderRadius`) e marque a janela como translúcida (`WindowPrePaintData::setTranslucent`), o que também pode resolver a limitação 1. O primeiro usa cabeçalhos instalados do KWin fora da API de efeitos; exige decisão expressa. **Resolvida em 2026-12-22 pela SPEC 0007 e pelo ADR 0002, por outro caminho.**
3. **Janela X11 sem botões se o plugin recusar iniciar.** Programas Wayland desenham a própria moldura; os X11 ficam sem nenhuma. O KWin ainda consegue fechá-los. O atalho Alt+F4 está registrado, mas o inicializador desliga os atalhos globais; comprovar na prova "Efeito e atalhos". O plugin do Orla nunca recusa iniciar por conta própria.
4. **Desfoque desligado com o KWin em uso.** A moldura só fica sólida na próxima leitura de configuração.
5. **Troca de plugin com o KWin em uso.** Leva 200 ms, e uma janela que abre nesse instante pode ficar com a moldura antiga. Na sessão real, a configuração deve existir antes de o KWin iniciar.
6. **Uma quebra do plugin não foi testada.** Ela derrubaria o KWin, como descrito nos riscos.
7. A fonte Onest não está instalada; o título usa a fonte do sistema.

### Mudanças nos utilitários de teste

- `tests/support/pointer.py`: ponteiro sintético, restrito a sessões aninhadas. Acusa quando o mouse real passa sobre a janela, o que causou uma falha intermitente.
- `tests/support/wayland_wire.py`: movido da SPEC 0004 para uso comum.
- `tests/support/nested_session.py`: um erro no começo da conexão deixava o KWin aninhado aberto. O encerramento agora funciona em qualquer momento; conferido com sete falhas provocadas. O erro que deu origem ao caso não foi identificado.

Fontes consultadas:

- https://github.com/KDE/kwin/blob/v6.8.4/src/decorations/decorationbridge.cpp
- https://github.com/KDE/kwin/blob/v6.8.4/src/xdgshellwindow.cpp
- https://github.com/KDE/kwin/blob/v6.8.4/src/plugins/blur/blur.cpp
- https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/scene/workspacescene.cpp (`collectDamage`), comparado com `master`
