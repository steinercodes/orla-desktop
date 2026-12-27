# SPEC 0015 — Visão geral

- Estado: implementada e verificada em 2026-12-23, com a opção A. A autorização de 2026-12-23 permite seguir para a próxima parte; a revisão do proprietário fica em aberto
- Data: 2026-12-23
- Etapa do roteiro: 4 (Configurações e janelas), parte 3 de 3
- Depende de: SPECs 0012, 0013 e 0014 (validadas)
- ADRs relacionados: 0001, 0002, 0007 e 0008; 0009

## Problema e objetivo

Falta ver todas as janelas de uma vez e organizar as áreas de trabalho com o mouse. O objetivo é a visão geral da captura 09: janelas reduzidas e ao vivo, faixa de áreas no alto, botões de organizar embaixo, com a barra e a doca funcionando normalmente. Ela conclui a Etapa 4.

## Escopo

**1. Janelas.** As janelas da área atual encolhem até caber na tela, na mesma escala, com ícone e título embaixo. O conteúdo continua ao vivo. Clicar vai para a janela; o botão no canto a fecha. Minimizadas não aparecem, como no protótipo.

**2. Faixa de áreas.** Miniatura de cada área, com seu papel de parede e o lugar das janelas. Permite trocar, criar, renomear e remover. O clique direito também muda a ordem e o papel de parede.

**3. Arrastar uma janela até uma área** a leva para lá. Soltar em "Nova área" cria uma e leva a janela.

**4. Organizar:** Em grade, Lado a lado, Em cascata e Fechar todas.

**5. Acesso:** `Meta+Q`, menu do Orla, botão novo na barra (ou na doca, sem barra), Configurações > Áreas de trabalho, e "Renomear" no menu de uma área.

**6. Vários monitores.** Cada monitor mostra as próprias janelas, com a mesma faixa e os mesmos botões.

**Fora do escopo**

- Gestos do touchpad e abrir ao levar o mouse ao canto da tela: o protótipo não tem.
- Procurar aplicativos digitando na visão geral: idem. `Meta` continua abrindo o menu.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Lugar e tamanho das janelas, da faixa e dos botões iguais aos do protótipo, com até 1 px de diferença, com 1, 3 e 10 janelas e nos seis estilos | `shell_drawing` (`overviewMatches`), `overview_layout` e `shell_overview_styles`: até 1 px | Atendido |
| R2 | O conteúdo das janelas continua ao vivo, inclusive vídeo ou texto que muda | `overview_effect_live`: janela que muda de cor | Atendido |
| R3 | Clicar numa janela a ativa e fecha a visão geral. O botão do canto fecha a janela, e as outras se rearrumam | `overview_goes_to_a_window` e `overview_closes_windows` | Atendido |
| R4 | Durante a visão geral, nenhum clique ou tecla chega às janelas | `overview_windows_get_no_input` | Atendido |
| R5 | Barra, doca, seus menus e o menu de aplicativos funcionam com a visão geral aberta. Abrir um aplicativo a fecha | `overview_bar_dock_and_menus` | Atendido |
| R6 | Trocar, criar, renomear, ordenar e remover áreas muda no KWin. As janelas de uma área removida continuam abertas | `overview_desktops` e `overview_name_from_the_bar` | Atendido |
| R7 | Arrastar uma janela até uma área, ou até "Nova área", a leva para lá. Soltar fora não muda nada | `overview_drag_to_a_desktop` e `overview_effect_dragged` | Atendido |
| R8 | Os três arranjos dão o mesmo resultado do menu Janela. "Fechar todas" pede a cada aplicativo que feche; quem tiver algo a salvar pode perguntar | `overview_arrangements` e `overview_closes_all`, com um aplicativo que pergunta antes de fechar | Atendido |
| R9 | Tudo funciona só com o teclado, com foco visível e nomes acessíveis. `Esc` volta ao estado anterior, com o teclado na janela de antes | `overview_only_the_keyboard` e `qml_overview` | Atendido |
| R10 | Janela que abre, fecha, muda de tamanho ou de título durante a visão geral aparece corretamente | `overview_changes_meanwhile` e `overview_effect_closed_window` | Atendido |
| R11 | Se o shell morrer com a visão geral aberta, as janelas voltam ao lugar em até 1 s e recebem cliques. Se o efeito não carregar, a visão geral informa o motivo e não abre pela metade | `overview_killed_shell`, `overview_without_the_effect` e `overview_effect_shell_ends` | Atendido |
| R12 | Claro, escuro, sólido, alto contraste e movimento reduzido. Texto branco sobre o fundo com contraste de ao menos 4,5:1 nos cinco papéis | `contrast` e `overview_appearances` | Atendido |
| R13 | Funciona de 1280 × 800 a 2560 × 1080, em escalas de 100 a 200%, com dois monitores e com janela em tela cheia | `overview_1280x800`, `_1920x1080`, `_2560x1080`, `_scales`, `_two_monitors` e `_full_screen` | Atendido |
| R14 | Custo registrado: abrir, em repouso e arrastar, com 1 e 10 janelas. Memória estável em 100 aberturas | `measure_overview.py release`, tabela abaixo | Atendido |
| R15 | Aceite da Etapa 4: aplicativos Qt, GTK e XWayland, 10 janelas, atalhos sem conflito, capturas 03, 09 a 11 e 17 a 23 conferidas | `kinds_*`, `shortcuts_*` e revisão das capturas, abaixo | Atendido |
| R16 | `tools/check.sh` completo e provas anteriores passando, sem resíduos, com o GNOME intacto | Resultado abaixo | Atendido |

## O que já foi medido

Rascunhos numa cópia do projeto, fora do repositório, em sessões KWin sem janela visível:

- **O shell pode desenhar tudo em volta das janelas.** Uma superfície entre o papel de parede e as janelas faz o fundo escuro e desfocado; outra, acima delas, recebe os cliques. A barra e a doca seguem reais: o menu do Orla abriu normalmente.
- **Um efeito do KWin pode só reduzir e mover as janelas**, que continuam sendo desenhadas pelo KWin, com moldura e cantos. Funcionou com nove janelas, uma delas em tela cheia.
- **Custo:** cerca de 10% de um núcleo ao abrir com nove janelas e 0% em repouso.
- **Shell morto no meio:** as janelas voltaram ao lugar.
- **Um efeito em script não basta:** ele não recebe informação do shell, nem pelo título da superfície nem por D-Bus. Precisa ser compilado, como o dos cantos.

Dois problemas já conhecidos, a resolver na implementação:

- **Texto serrilhado em miniaturas pequenas.** Com nove janelas (escala de 28%), o texto miúdo fica quebrado, porque o KWin reduz a imagem sem suavizar.
- **Teclado:** depois de fechar um menu da barra, as teclas foram para o terminal, não para a visão geral.

## Referência visual

Captura 09; `.ovs .ovd .ovt .ovm .ovn .ova .ovx .ovl` de `design/orla-kit.css`; `ovGeo()`, `cells()`, `ovDrag()` e `deskMenuOf()` de `design/Main.dc.html`.

Diferenças necessárias:

| Item | No protótipo | No Orla |
|---|---|---|
| Teclado | Só `Tab` | Também setas entre as janelas, `Enter` e `Esc` |
| Monitores | Um | Um conjunto em cada |
| Atalho | `Alt+Q` | `Meta+Q`, como em `dados/atalhos.json` |

## Arquitetura

- **`src/shell`:** calcula os lugares e desenha fundo, faixa, títulos e botões, com os componentes existentes. A conta é comparada com o código do protótipo.
- **`src/overview`:** efeito pequeno, compilado. Recebe a lista de janelas e lugares, anima e devolve tudo ao fim. Não desenha interface, não lê conteúdo e não decide nada.
- **Conversa:** interface D-Bus própria, dentro do KWin. Só o processo do shell é atendido. Se ele sair do barramento, o efeito desfaz tudo.
- **Áreas e arranjos:** pelas interfaces que já existem.
- **Nada a instalar.** Usa os cabeçalhos do KWin, já necessários para o efeito dos cantos.

## Decisão pedida

**Quem desenha a visão geral**

| Alternativa | Avaliação |
|---|---|
| **A. Shell desenha e um efeito compilado move as janelas (recomendada)** | Barra e doca continuam reais, como na captura 09. Reaproveita os componentes e a acessibilidade do shell. Custo: mais um efeito em C++ dentro do KWin, a recompilar a cada atualização dele, como o dos cantos |
| B. Tudo num efeito QML dentro do KWin | Sem C++ novo. Mas o efeito captura a tela inteira: barra e doca virariam imagens, sem clique, ou teriam de ser refeitas ali. Uma falha na interface poderia derrubar o KWin |

## Riscos e recuperação

- **Defeito no efeito derruba o KWin.** O código fica pequeno, com os testes de falha das SPECs 0007 e 0013.
- **Janela presa fora do lugar:** o efeito só muda o desenho, nunca a posição real. Encerrá-lo basta para voltar ao normal.
- **Texto serrilhado:** a solução prevista é suavizar a imagem no próprio efeito. Se não couber num código pequeno, registro a limitação e mostro a você antes de seguir.
- **Máquina:** nada instalado nem configurado fora do repositório. Reverter o commit remove tudo.

## Plano

Cada passo começa pelos testes:

1. Efeito: animar, manter, desfazer e falhar com segurança; nitidez das miniaturas.
2. Conta dos lugares contra o protótipo.
3. Fundo, janelas, títulos, fechar e teclado.
4. Faixa de áreas, renomear, menu e arrastar.
5. Botões de organizar e os acessos.
6. Monitores, escalas, tela cheia, falhas, medições e ADR 0009.
7. Aceite da Etapa 4, repetição de todas as provas e demonstração, com a sessão aberta para você usar.

## Evidências e limitações

### Resultado das verificações (R16)

`tools/check.sh` em 2026-12-23, em cerca de 16 minutos: 15 das 16 verificações passaram. Na última, os testes com sanitizers, 153 de 154 passaram, e o teste de som da SPEC 0016 falhou por uma corrida no próprio teste. Corrigido o teste, ele passou 300 vezes seguidas com a máquina ocupada, e a suíte com sanitizers foi repetida inteira: **154 de 154**. São 154 testes em cada versão, 124 deles em sessões KWin próprias. A verificação completa se repete no fim da SPEC 0016.

Provas 0001 a 0010 repetidas: 9 projetos com `ctest` e 20 conjuntos de integração, todos passando.

Máquina comparada com o estado registrado antes desta parte: processos do GNOME, arquivos do KDE e serviços idênticos. Nas preferências do GNOME há uma entrada nova na lista de aplicativos com avisos (`com-anthropic-claude`), que o próprio GNOME criou para outro programa. O único soquete a mais é o da sessão de demonstração, ainda aberta. Nada foi instalado.

### Medições (R14)

Um monitor simulado de 1440 × 900, na RTX 4060 Ti, versão de entrega, com movimento. Porcentagem de um núcleo, com `python3 tests/shell/measure_overview.py release`:

| Situação | Shell, 1 janela | KWin, 1 janela | Shell, 10 janelas | KWin, 10 janelas |
|---|---|---|---|---|
| Abrir e fechar sem parar | 7,0% | 17,2% | 7,0% | 34,0% |
| Aberta, em repouso | 0,0% | 0,0% | 0,0% | 0,0% |
| Arrastando uma janela | 11,1% | 23,9% | 12,6% | 35,3% |

Memória com três janelas, em MiB:

| Aberturas | 0 | 20 | 40 | 60 | 80 | 100 |
|---|---|---|---|---|---|---|
| Shell | 153 | 181 | 182 | 182 | 182 | 182 |
| KWin | 155 | 156 | 157 | 157 | 158 | 158 |

O shell sobe na primeira abertura, porque as superfícies ficam prontas para a próxima, e depois não cresce. O KWin sobe 3 MiB em 100 aberturas.

### Aceite da Etapa 4 (R15)

- Aplicativos Qt, GTK e XWayland abrem, recebem moldura, ocupam lugares, aparecem na visão geral e fecham (`test_kinds.py`).
- Dez janelas ao mesmo tempo, na visão geral e nos arranjos.
- Nenhuma tecla do Orla aparece duas vezes no registro de atalhos do KWin.
- Capturas 03, 09, 10, 11 e 17 a 23 comparadas com o Orla. As diferenças estão nas SPECs 0012 a 0015.

### Diferenças em relação ao protótipo

Além das previstas acima:

- **Botões de organizar sem janelas** ficam apagados, porque não fazem nada. No protótipo têm a mesma aparência de sempre.
- **Sombra suave atrás do texto branco**, só onde o papel de parede não dá contraste de 4,5:1.
- **Doca que se esconde:** aparece durante a visão geral, e as janelas deixam espaço para ela.
- **Trocar de área pela faixa** não desliza a tela; as janelas da nova área aparecem nos seus lugares.
- **Teclas a mais:** `Delete` fecha a janela marcada, `F2` renomeia a área e a tecla de menu abre o menu dela.
- **`Meta+Q`** no lugar de `Alt+Q`.

### Problemas que os testes acharam

1. **Esc ao arrastar uma janela encaixada**, num programa lento, valia como soltar: a janela ia para o lugar sob o ponteiro. O script esperava 80 ms fixos pela resposta do programa. Agora ele reconhece o cancelamento pelo próprio KWin, sem espera (`windows_escape_cancels_the_drag_of_a_slow_application`). Defeito da SPEC 0013.
2. **Teclas de janela durante a oferta** de preencher o espaço iam para a oferta, e não para a janela recém-encaixada. Corrigido. Defeito da SPEC 0013.
3. **Resposta à oferta** às vezes devolvia o teclado à janela anterior. Corrigido.
4. **Dois monitores:** o teclado ficava no monitor errado ao abrir a visão geral. Corrigido.
5. **Texto serrilhado** nas miniaturas, previsto no plano: o efeito agora faz a média dos pontos (`overview_effect_small_text`).

Três testes que falhavam só com a máquina ocupada também foram corrigidos: um começava antes de o shell abrir em todos os monitores, um esperava um tempo fixo por uma preferência e um dependia do aviso do `kwriteconfig6`, que às vezes se perde.

### Limitações

- Com a oferta de preencher o espaço na tela, `Meta+X`, `Meta+M` e `Alt+F4` não agem; `Esc` a fecha antes.
- Os botões de fechar das janelas só existem para um leitor de tela quando a janela está marcada ou sob o ponteiro.
- **Leitor de tela real (Orca) não foi testado.**
- O efeito precisa ser recompilado a cada atualização do KWin, como o dos cantos. Sem ele, a visão geral informa o motivo e não abre. A automação disso é da Etapa 8.
