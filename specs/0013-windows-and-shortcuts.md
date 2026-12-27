# SPEC 0013 — Janelas e atalhos

- Estado: validada pelo usuário em 2026-12-23, com as decisões 1A e 2A
- Data: 2026-12-23
- Etapa do roteiro: 4 (Configurações e janelas), parte 1 de 3
- Depende de: SPECs 0006, 0007 e 0012 (validadas)
- ADRs relacionados: 0001, 0002, 0006 e 0007

## Problema e objetivo

Na primeira sessão, as janelas usam a moldura do KDE, encaixam sem o espaço do estilo escolhido e obedecem aos atalhos do KWin. O objetivo é que janelas de aplicativos externos tenham a moldura, os encaixes, os arranjos, o alternador e os atalhos do protótipo, com o KWin original.

## Divisão da Etapa 4

A etapa reúne três trabalhos grandes, cada um com SPEC, demonstração e validação próprias:

| Parte | Conteúdo |
|---|---|
| **1. Esta SPEC** | Moldura, encaixes, arranjos, alternador e atalhos |
| 2 | Aplicativo Configurações: estilos, aparência, papel de parede, barra, doca, áreas, janelas, atalhos e aplicativos; arrastar ícones da doca |
| 3 | Visão geral |

As janelas vêm primeiro porque as páginas Janelas e Atalhos de Configurações precisam de algo real para ajustar.

## Escopo

1. **Moldura:** três desenhos de botões (cápsula, largos e discos), à esquerda ou à direita, título no início ou no centro, cantos de 0 a 24 px. Clara, escura, sólida e em alto contraste. Muda ao vivo com o estilo.
2. **Encaixe arrastando:** laterais, quatro cantos e topo, com prévia e o espaço do estilo entre as janelas. Ao arrastar para fora, a janela volta ao tamanho anterior.
3. **Divisória:** redimensionar uma janela encaixada ajusta as vizinhas.
4. **"Completar este espaço":** depois de encaixar uma janela, o Orla oferece as outras.
5. **Painel de arranjos:** seis divisões da tela, ao parar o mouse no botão de maximizar. Inclui "Sempre visível", "Em todas as áreas" e "Mover para".
6. **Arranjos:** em grade, lado a lado e em cascata, no menu Janela.
7. **Menu da janela** com o visual do Orla, pelo clique direito no título.
8. **Alternador** de janelas com `Alt+Tab` e `Meta+W`.
9. **Atalhos** do protótipo para tudo que já funciona.
10. **Preferências guardadas:** encaixar nas bordas, sugerir a janela ao lado e abrir maximizadas. A tela para mudá-las vem na parte 2.

**Fora do escopo**

- Tela para trocar atalhos e molduras dos aplicativos próprios (parte 2). `Meta+Q` (parte 3).
- Atalhos sem função ainda: Avisos, Arquivos, Bloquear, som, microfone e brilho.
- Reabrir as janelas da última sessão (Etapa 6).

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | A moldura segue o protótipo nos seis estilos, clara e escura, com até 1 px de diferença, em repouso, com o mouse em cima, pressionada, ativa e inativa | `frame` (55 casos); `shell_frame_matches_the_approved_pictures` | Atendido |
| R2 | Trocar estilo, tema, vidro ou contraste muda as janelas abertas na hora | `shell_frame_follows_the_appearance_at_once` | Atendido |
| R3 | Aplicativos Qt e X11 e o Alacritty recebem a moldura. Firefox e aplicativos GTK mantêm a deles, sem moldura dupla | Alacritty e Qt, também em X11, com a moldura; editor GTK e Firefox só com a deles | Atendido |
| R4 | Se a moldura, o efeito dos cantos ou o script falhar ou faltar, a sessão abre e as janelas continuam com como fechar | `shell_frame_without_*`: sem os plugins, só sem os cantos e sem o script | Atendido |
| R5 | Cada zona de encaixe tem a posição do protótipo, até 1 px, nos seis estilos e em quatro resoluções. A prévia mostra o lugar exato antes de soltar | `places` (86 casos, contra o código do protótipo); `shell_windows_places_*` | Atendido |
| R6 | Arrastar para fora restaura o tamanho. Esc durante o arraste cancela. Trocar de estilo reajusta as janelas encaixadas | `shell_windows_escape_*`, `_windows_follow_the_style` | Atendido |
| R7 | A divisória ajusta as vizinhas sem sobreposição e sem passar dos limites do protótipo | `shell_windows_divider_*` | Atendido |
| R8 | "Completar este espaço", o painel de arranjos e o menu da janela funcionam com mouse e teclado e agem na janela certa | `shell_menus_*`; medidas em `shell_drawing` | Atendido |
| R9 | Grade, lado a lado e cascata iguais ao protótipo com 1 a 10 janelas, inclusive as que têm tamanho mínimo | `shell_menus_arrangements`; `_window_with_a_large_smallest_size` | Atendido |
| R10 | O alternador mostra as janelas da mais recente para a mais antiga, avança, volta com `Shift` e troca ao soltar a tecla | `shell_shortcuts_switcher`; medidas em `shell_drawing` | Atendido |
| R11 | Cada atalho da tabela executa sua ação, com outra janela em foco, e nenhuma tecla tem dois donos. `Ctrl` sozinho com outra tecla chega sempre ao aplicativo | `shell_shortcuts_*` | Atendido |
| R12 | Com 1 a 3 monitores e escalas de 100 a 200%, encaixes ficam no monitor do ponteiro e a moldura fica nítida | `shell_windows_places_with_*`; capturas em resolução nativa | Atendido |
| R13 | Matar o `orla-shell` com janelas encaixadas não move nem fecha nenhuma. Encaixes e atalhos voltam com ele | `shell_windows_killed_shell_*`, `shell_shortcuts_shell_that_comes_back` | Atendido |
| R14 | Custo registrado: CPU e memória com 1 e 10 janelas, e ao arrastar. Memória estável em 100 aberturas | Medições abaixo | Atendido |
| R15 | `tools/check.sh` completo e provas anteriores passando, sem resíduos, com o GNOME intacto | Resultado abaixo | Atendido |

## O que já foi medido

Rascunhos fora do repositório, em sessões sem janela visível, e leitura do código do KWin 6.8.4:

1. **O encaixe do próprio KWin não serve.** Ele não deixa espaço entre janelas, e não há configuração para isso.
2. **Um script do KWin resolve.** No estilo Ilhas, encaixou à esquerda em 8, 51, 708 × 763 e no canto em 724, 51, 708 × 378, exatamente como na regra do protótipo.
3. **A prévia do KWin também não serve.** Ele a esconde a cada movimento do mouse. O shell vai desenhá-la.
4. **O shell consegue mandar no script.** O script fica à espera de uma ordem por D-Bus e a executa em 1 a 2 ms. A espera vence em cerca de 25 s e precisa ser renovada antes.
5. **Alternador próprio funciona.** É preciso desligar um destaque do KWin que, durante a troca, esconde até o papel de parede.
6. **Visão geral (parte 3) é viável.** Um efeito em QML mostrou as janelas ao vivo, com clique, Esc e cerca de 1% de CPU parado.

## Referência visual

Capturas `17` a `23` e `32`; `.win`, `.wh`, `.wt`, `.caps`, `.sheet`, `.asst` e `.lay` de `design/orla-kit.css`; `wm.zone()`, `wm.snap()`, `wm.split()`, `wm.tile()`, `wm.columns()`, `wm.cascade()` e `wm.LAYOUTS` de `design/orla-janelas.js`; `dragWin()`, `hub()` e o alternador de `design/Main.dc.html`.

Diferenças previstas:

- O fundo aparece sem desfoque no pequeno espaço entre o canto arredondado do conteúdo e a moldura (ADR 0002).
- Aplicativos com moldura própria abrem o menu de janela do KWin, não o do Orla.
- No protótipo, a prévia fica atrás de todas as janelas e some quando há outra ali. Tento deixá-la visível sobre as outras; se o KWin não permitir, fica como no protótipo.

## Arquitetura

```
src/decoration/     moldura (plugin KDecoration3, em C++)
src/corners/        cantos do conteúdo (efeito da ADR 0002, agora no produto)
kwin/scripts/       encaixes, divisória e arranjos
kwin/tabbox/        alternador
src/shell/          prévia, "Completar este espaço", painel de arranjos, menu e atalhos do Orla
resources/session/  ajustes iniciais do KWin
```

- **Quem decide e quem desenha:** o script conhece as janelas e aplica posições. O shell desenha tudo o que aparece, com os componentes já existentes. Sem o shell, o encaixe por arraste continua, só sem prévia.
- **Contas dos encaixes:** um arquivo só, sem dependência do KWin, comparado com o código do protótipo.
- **Moldura:** lê as mesmas preferências do Orla. As cores e medidas passam pelo mesmo teste do `Theme`.
- **Atalhos:** funções que o KWin já tem recebem as teclas do Orla. As do Orla são registradas por `KGlobalAccel` ou pelo script. As teclas padrão do KWin que conflitam saem antes de ele abrir, só no perfil da sessão.
- **Tudo é carregado da pasta do projeto**, com opções novas e testadas no inicializador. Nada é instalado.

## Atalhos

| Teclas | Ação | O que o KWin fazia com elas |
|---|---|---|
| `Meta`, `Meta+K` | Menu de aplicativos | Livre |
| `Meta+T` | Abrir o terminal | Editor de blocos |
| `Meta+W`, `Alt+Tab` | Alternar entre janelas | Visão geral; mesma função |
| `Meta+X`, `Alt+F4` | Fechar | Livre; mesma função |
| `Meta+M` | Minimizar | Livre |
| `Meta+↑` / `Meta+↓` | Maximizar / restaurar ou minimizar | Encaixes do KWin |
| `Meta+←` / `Meta+→` | Encaixar | Encaixes do KWin |
| `Meta+G` | Organizar em grade | Grade de áreas |
| `Meta+D` | Mostrar a área de trabalho | Mesma função |
| `Meta+PgDn` / `Meta+PgUp` | Próxima área / anterior | Minimizar e maximizar |
| `Meta+1` a `9` | Ir para a área | Livre |
| `Meta+Shift+` `PgDn`, `PgUp`, `1` a `9` | Levar a janela junto | Livre |
| `Meta+Shift+N` | Nova área | Livre |

O KWin também usa `Ctrl+F1` a `F4`, `F7`, `F9` e `F10`. No Orla, essas teclas ficam livres para os aplicativos. Os demais atalhos do KWin que não conflitam continuam valendo.

## Decisões pedidas

**1. Tamanho da etapa**

| Alternativa | Avaliação |
|---|---|
| **A. Três partes, como na tabela acima (recomendada)** | Cada parte é demonstrada e validada antes da próxima, como você pediu para as etapas |
| B. Etapa 4 inteira de uma vez | Uma validação só, muito maior, e problemas nas janelas aparecem tarde |

**2. Teclas de zoom do KWin.** Ele usa `Meta+=`, `Meta+-` e `Meta+0` para ampliar a tela. O protótipo reserva essas teclas para o volume, na Etapa 5.

| Alternativa | Avaliação |
|---|---|
| **A. Mover o zoom para `Meta+Ctrl+=`, `-` e `0` já agora (recomendada)** | A ampliação continua disponível para quem precisa dela, e as teclas não mudam de função depois. As combinações novas estão livres |
| B. Tirar o zoom | Fiel ao protótipo, que não o prevê, mas remove um recurso de acessibilidade |

## Riscos e recuperação

- **A moldura e os cantos rodam dentro do KWin.** Um defeito grave derruba a sessão aninhada, nunca a do GNOME. O código fica pequeno e repete os testes de falha das SPECs 0006 e 0007.
- **Depende da versão do KWin.** Plugins compilados precisam ser refeitos a cada atualização; o de outra versão é recusado, e a sessão usa a moldura padrão.
- **Animação do encaixe.** O KWin pode não animar uma posição aplicada por script. Se não der, a janela muda de lugar sem deslizar, e registro a diferença.
- **Aplicativos com tamanho mínimo** podem não caber numa zona pequena. Eles ficam no tamanho mínimo, sem sair da tela.
- **Máquina:** nada instalado nem configurado fora do repositório. Para desfazer, basta reverter o commit.

## Plano

1. Regras de encaixe e arranjo contra o protótipo, com o teste antes.
2. Script, prévia e conversa com o shell; falhas do shell e do script.
3. Moldura e cantos nos seis estilos.
4. Divisória, "Completar este espaço", painel de arranjos e menu da janela.
5. Atalhos e alternador.
6. Monitores, escalas, aplicativos reais, medições e ADR 0007.
7. Repetição de todas as provas e demonstração, com a sessão aberta para você usar.

## Evidências e limitações

### Resultado das verificações (R15)

`tools/check.sh` em 2026-12-23: **todas as 16 verificações passam**, em cerca de 6 minutos, nas versões de desenvolvimento, entrega e sanitizers. São 91 testes em cada uma, 71 deles em sessões KWin próprias. Com sanitizers, o teste do alternador é pulado (ver Limitações).

Provas 0001 a 0010 repetidas: 9 projetos com `ctest` e 20 conjuntos de integração. Na primeira rodada, 28 dos 29 passaram; a prova do bloqueio (SPEC 0010) teve 2 falhas em 28 casos, ambas em contraprovas:

- **Tela de outro pacote:** o teste aceitava a tela preta que o KWin mostra antes de desenhar. Corrigido no teste.
- **Desbloqueio com a proteção de teclado desligada:** esperou demais uma única vez. Não se repetiu em 10 execuções seguidas, seis delas com 12 laboratórios ao mesmo tempo. Causa não identificada. O desbloqueio normal não falhou nenhuma vez.

Repetida, a prova do bloqueio passou nos 28 casos.

### Medições (R14)

Um monitor simulado de 1440 × 900, na RTX 4060 Ti, versão de entrega, com `python3 tests/shell/measure_windows.py release`. Processador em porcentagem de um núcleo; memória própria de cada programa:

| Situação | Shell | KWin |
|---|---|---|
| 1 janela, em repouso | 169 MiB; 0,0% | 154 MiB; 0,0% |
| 10 janelas, em repouso | 171 MiB; 0,0% | 162 MiB; 0,0% |
| Arrastando, com 1 janela | 2,6% | 10,1% |
| Arrastando, com 10 janelas | 2,4% | 21,3% |
| Arrastando, com 10 janelas e sem moldura, cantos e script | 2,7% | 4,8% |

Memória depois de abrir e fechar 120 janelas: shell de 171 para 172 MiB, KWin de 153 para 154 MiB. Sem meta: os números servem para comparar versões futuras.

### Diferenças em relação ao protótipo

- **Aplicativos com moldura própria** (Firefox, GTK) mantêm a deles e abrem o menu de janela do KWin. `Alt+F3` também abre o do KWin.
- **Cantos do conteúdo:** no pequeno espaço entre o arco e a moldura, o fundo aparece sem desfoque (ADR 0002).
- **Janela que muda de lugar** sem deslizar: o KWin não anima posições aplicadas por script.
- **Título de janela inativa no tema claro** um pouco mais escuro, para manter o contraste mínimo de 4,5:1.
- **Botão que a janela não aceita** não é desenhado. No protótipo todas as janelas têm os três.
- **Alternador:** uma fileira maior que a tela anda para mostrar a janela marcada, e clicar em uma a escolhe. O protótipo não previa nenhum dos dois casos.
- **Ícones:** a moldura e o alternador mostram o ícone do próprio aplicativo; a doca continua com os genéricos do Orla para navegador e terminal.
- **Nova área:** passa a ser mostrada ao ser criada, como no protótipo. Na Etapa 3 ela era criada em segundo plano.
- Fora isso, painel, menu, oferta e alternador têm as medidas do protótipo, até 1 px.

### O que mudou em relação ao plano

1. **Teclas dadas com a sessão aberta**, e não antes de o KWin abrir. O arquivo de atalhos não aceita valores iniciais de outra pasta. Isso ocorre uma vez por perfil; depois, o que a pessoa trocar permanece. Ver ADR 0007.
2. **Teclas com número dependem do teclado.** Com `Shift`, o KWin entrega o símbolo, que muda de um teclado para outro. O Orla lê o teclado em uso.
3. **A prévia fica atrás só da janela arrastada**, visível sobre as outras, como a SPEC pretendia.

### Problemas que os testes acharam

1. **Tela preta em "Mostrar área de trabalho"**, também pelo menu, desde a Etapa 3. O KWin escondia o papel de parede, a barra e a doca. Corrigido.
2. **Duas janelas no mesmo lugar** ao organizar logo depois de abri-las. O KWin repunha a posição antiga. O script agora confere e repete.
3. **Painel de arranjos sem efeito:** ele se fechava antes de informar qual janela mover. Corrigido.
4. **Painel não abria com o botão direito** e podia fechar com o mouse já dentro dele. Corrigidos.
5. **Divisória que parava antes do mouse:** o KWin grudava a borda na janela vizinha, que se movia junto. Desligado nos ajustes da sessão.
6. **Teclado sem dono** depois de sair da doca com a máquina ocupada, defeito da Etapa 3. O Orla agora lembra a última janela usada.
7. **`Meta+Shift+6` no teclado brasileiro** deixava de valer na sessão seguinte, porque a tecla do trema é gravada com texto inválido. Corrigido.

### Limitações

- **Os plugins precisam ser refeitos a cada atualização do KWin.** Até lá, a sessão abre com a moldura padrão.
- Botões da moldura e alternador não são lidos por leitor de tela, e a moldura não mostra dicas. As mesmas ações estão no menu Janela, que é acessível.
- Trocar o teclado com a sessão aberta só atualiza as teclas com número na sessão seguinte.
- A velocidade das animações do próprio KWin ainda não segue a preferência de movimento reduzido.
- Os nomes das ações do Orla no registro de atalhos do KDE estão em inglês. Eles só aparecem em programas do KDE.
- Uma janela pode ser arrastada para fora da tela, como o KWin permite. O protótipo não deixa.
- O KWin às vezes registra "Failed to allocate a graphics buffer for a swapchain" ao abrir um alternador, inclusive o dele. Sem efeito visível.
- Com sanitizers, a moldura e os cantos entram sem essa instrumentação, porque o KWin não os carregaria. O alternador fica de fora e é testado nas outras duas versões.
- Monitores e escalas foram testados em simulação. Teclado e mouse dos testes são sintéticos.

### Fica para as próximas partes

- **Parte 2:** aplicativo Configurações, com telas para trocar atalhos e o comportamento das janelas; arrastar ícones da doca; escolher o terminal.
- **Parte 3:** visão geral e `Meta+Q`.
