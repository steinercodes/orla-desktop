# SPEC 0002 — Cliente Qt de prova no KWin aninhado

- Estado: validada pelo proprietário em 2026-12-22
- Responsável e data: Claude Code; 2026-12-22
- Etapa do roteiro: Etapa 1, segunda prova prática
- Depende de: SPEC 0001 (validada)
- ADRs relacionados: nenhum

## Problema e objetivo

Provar que um programa Qt 6/QML compilado neste projeto roda dentro da janela KWin aninhada, recebe teclado e ponteiro, redimensiona e encerra a sessão aninhada ao sair, sem nunca abrir no GNOME.

## Escopo e fora de escopo

- No escopo: programa mínimo e descartável em `tests/nested-client/`, seus testes, e o isolamento da sessão em `tools/run-nested.sh` (variáveis do X11, ativação de serviços e layout do teclado).
- Fora do escopo: LayerShellQt, shell, `Theme` e componentes do Orla, CMake da raiz (Etapa 2), XWayland, decoração própria, serviços e instalação do programa no sistema.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Compila com CMake e Ninja, sem avisos do compilador nem do `qmllint` | Log de build e lint | Verificado |
| R2 | Recusa iniciar fora da sessão aninhada, com mensagem clara e código diferente de 0 | Qt Test da regra e execução real no GNOME sem abrir janela | Verificado, código 3 |
| R3 | O inicializador não repassa `DISPLAY` nem `XAUTHORITY` do anfitrião | Teste de regressão escrito antes da correção; ambiente do programa em execução | Verificado |
| R4 | A janela do programa aparece dentro do KWin, não no GNOME | Confirmação visual do proprietário e plataforma/socket exibidos | Verificado; confirmado pelo proprietário |
| R5 | Digitação (com acentos), clique, Tab e Enter funcionam | Qt Quick Test e confirmação do proprietário | Verificado; confirmado pelo proprietário |
| R6 | Redimensionar a janela do programa atualiza o tamanho exibido | Qt Quick Test e confirmação do proprietário | Verificado; confirmado pelo proprietário |
| R7 | Fechar o programa encerra o KWin aninhado, sem processo nem socket restante | `--exit-with-session`, lista de processos e sockets, código de saída registrado | Verificado; o proprietário fechou pela barra de título do programa, código 0, sem resíduos |
| R8 | GNOME intacto | Mesma comparação antes/depois da SPEC 0001 | Verificado, sem diferenças |
| R9 | O barramento privado não ativa serviços do sistema (portais, gvfs) | Teste do inicializador e lista de nomes no barramento real | Verificado |
| R10 | O teclado aninhado usa o layout do sistema | Teste do inicializador e layout recebido pelos clientes | Verificado (`br`) |

## Referência visual e estados

Prova técnica sem visual final, conforme `docs/roteiro.md`. Não usa nem altera o design aprovado. O KWin pode desenhar a barra de título padrão do KDE em volta do programa; isso é esperado aqui e não representa o visual do Orla.

## Arquitetura e capacidades

- `tests/nested-client/`: projeto CMake independente, com `CMakePresets.json`, uma classe C++ que decide se a sessão é aninhada, uma janela QML e os testes.
- Regra de início: `WAYLAND_DISPLAY` começa com `orla-dev-` e a plataforma Qt é `wayland`. A regra recebe o ambiente como parâmetro, para ser testável.
- Disponíveis: Qt 6.12.1 com Quick, Templates, Test e QuickTest; `qmllint` em `/usr/lib/qt6/bin`.
- Instalados para esta prova: `cmake` 4.5.2 e `ninja` 1.13.2, que trazem `cppdap`, `jsoncpp` e `rhash` (cerca de 17 MiB de download, estimativa pela base local do pacman).
- `extra-cmake-modules` não é necessário nesta prova.

## Riscos, segurança e recuperação

- Antes desta spec, `tools/run-nested.sh` não limpava `DISPLAY`. Um programa Qt que não consiga usar Wayland pode tentar X11 e abrir no GNOME; R2 e R3 tratam disso.
- Instalação somente com `pacman -S`, sem `-y`, para não causar atualização parcial. Se o espelho não tiver mais essas versões, parar e decidir com o proprietário.
- Retorno: `pacman -Rs cmake ninja` remove os pacotes; o commit inicial permite desfazer o código.

## Plano de testes

1. Qt Test da regra de início: sessão aninhada, sessão do GNOME, variável ausente, plataforma `xcb`.
2. Qt Quick Test da janela com plataforma `offscreen`: digitação, clique, teclado e redimensionamento.
3. `tools/test_run_nested.py` com os novos casos de X11, barramento privado e layout do teclado.
4. Integração real no KWin aninhado, com confirmação do proprietário.

## Evidências e limitações

Execução em 2026-12-22, no mesmo ambiente da SPEC 0001, com `cmake` 4.5.2 e `ninja` 1.13.2 instalados pelo proprietário.

| Verificação | Resultado |
|---|---|
| `cmake --preset dev` e `cmake --build --preset dev` | Sem avisos, com avisos tratados como erro |
| `qmllint` no módulo e no arquivo de teste | Sem avisos |
| `clang-tidy` (bugprone, performance, analyzer) | Sem avisos, após remover da cópia de `compile_commands.json` uma opção exclusiva do GCC |
| `ctest --preset dev` | 3 de 3, estável em 30 repetições |
| `python3 tools/test_run_nested.py` | 10 de 10; os 3 casos novos falharam antes das correções |
| Execução direta no GNOME | Recusada com código 3, sem abrir janela |
| Abertura final no KWin aninhado | Layout `br`, só nomes do KWin no barramento privado, sem `DISPLAY`; encerrada com código 0 |
| Resíduos | Nenhum processo, socket ou coredump |
| Anfitrião antes/depois | Sem diferenças; montagens `doc` e `gvfs` do GNOME intactas |
| `python3 tools/validate-package.py` | Passou |

### Descobertas

1. **Portais no barramento privado:** na primeira abertura, o Qt pediu `org.freedesktop.portal.Desktop` e o barramento iniciou portais, gvfs e acessibilidade, que tentaram montar `/run/user/1000/doc` e `/run/user/1000/gvfs`, já em uso pelo GNOME. As montagens falharam sem dano. `tools/nested-session-bus.conf` remove a ativação. A prova de portais precisará iniciar explicitamente o que usar.
2. **Layout do teclado:** sem configuração própria, o KWin aninhado usa o layout americano. `--locale1` lê o layout do sistema; se o GNOME usar outro diferente do sistema, haverá divergência.
3. **Foco na primeira janela:** o Qt ativa a janela antes de entregar o foco ao item, na volta seguinte do laço de eventos. Os testes QML devem esperar pelo foco do item, não só por `active`.

### Limitações

- Mensagens do KWin sem efeito observado: `Input method is trying to show itself but without a context` e, ao encerrar, `Could not delete render time query because no context is current`.
- `clang-format` não executado: o projeto ainda não tem configuração, prevista para a Etapa 2.
- Não testado: XWayland, várias saídas, outros tamanhos do KWin, escala diferente de 1 e sanitizers.
- `.orla-dev/` guarda uma pasta por abertura, ignorada pelo Git e mantida até decisão do proprietário.
