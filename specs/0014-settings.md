# SPEC 0014 — Aplicativo Configurações

- Estado: aprovada pelo usuário em 2026-12-23, com as decisões 1A, 2A e 3A; implementada e validada em 2026-12-23
- Data: 2026-12-23
- Etapa do roteiro: 4 (Configurações e janelas), parte 2 de 3
- Depende de: SPECs 0011, 0012 e 0013 (validadas)
- ADRs relacionados: 0005, 0006, 0007 e 0008

## Problema e objetivo

O Orla já guarda e aplica dezenas de preferências, mas a pessoa só consegue mudar algumas, por menus. O objetivo é o primeiro aplicativo próprio do Orla: Configurações, com a aparência das capturas 10 e 11, mudando de verdade tudo o que já tem função.

## Escopo

**1. Janela de aplicativo próprio.** Vidro contínuo do título à lateral, folha de conteúdo, tamanho inicial de 1000 × 680 e mínimo de 420 × 400. É a base dos outros oito aplicativos.

**2. Início e doze seções**, três delas dependentes da decisão 1

| Seção | O que muda |
|---|---|
| Início | Miniatura do arranjo atual, nome do computador, modo escuro e acesso às áreas de trabalho |
| Estilos | Os seis estilos; salvar e excluir estilos próprios |
| Aparência | Tema, seis destaques e cor livre, letra, tamanho do texto, transparência, animações e relógio da área de trabalho |
| Papel de parede | Os cinco papéis, ajuste, desfoque, escurecimento, troca automática e um papel por área |
| Barra | Posição, formato e o que mostrar |
| Doca | Posição, formato, alinhamento, tamanho, comportamento e aplicativos fixados |
| Áreas de trabalho | Criar, renomear, ordenar e remover |
| Janelas | Botões, título, cantos, espaço, encaixe, abrir maximizadas e organizar agora |
| Atalhos | Trocar as teclas de cada ação e restaurar as originais |
| Aplicativos | Abrir ao iniciar; navegador e terminal padrão |
| Data e hora | Relógio de 24 horas, segundos e data |
| Acessibilidade | Alto contraste, tamanho do texto, ponteiro grande, menos movimento e foco destacado |
| Sobre | Informações reais do sistema. Desde 2026-12-27, a pedido do proprietário, também os créditos: quem criou o Orla, pelo nome público da conta, e a página do projeto no GitHub, que abre no navegador escolhido |

**3. Procurar um ajuste**, com resultados de todas as seções.

**4. Acesso:** `Meta+,`, menu do Orla, clique direito na área de trabalho e ícone na doca. A janela provisória de estilos sai.

**5. Arrastar ícones da doca** para mudar a ordem.

**Fora do escopo**

O que ainda não tem função não aparece, como nas partes anteriores:

- Som, Wi-Fi, Bluetooth, Tela, Energia, Avisos e "Não perturbe" (Etapa 5).
- Contas, Tela de bloqueio, renomear o computador e reabrir janelas (Etapa 6).
- Arquivos, Armazenamento, Cópia e versões, ícones da área de trabalho, início da semana e usar uma imagem própria como papel de parede, que o protótipo faz pela Galeria (Etapa 7).
- Botão "Visão geral" (parte 3).

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | A janela segue as capturas 10 e 11, com até 1 px de diferença, em claro, escuro, sólido e alto contraste. Não há emenda entre moldura e conteúdo | `qml_settings` (todas as seções, medidas do protótipo no Firefox), `controls`, `shell_settings_no_seam_*`; capturas nos quatro modos | Atendido |
| R2 | Cada controle muda o que promete na sessão aberta, em até 1 s, e a escolha continua na sessão seguinte | `qml_settings` (cada controle grava o seu valor), `shell_preferences_*` e `shell_settings_changes_reach_the_session` (o efeito na sessão) | Atendido |
| R3 | Mudança feita fora (menu da doca, outro programa) aparece em Configurações sem reabrir | `shell_settings_changes_of_others_appear` | Atendido |
| R4 | Um estilo próprio pode ser salvo, usado e excluído. O arranjo volta exato | `desktop`, `qml_settings`, `shell_settings_own_style` | Atendido |
| R5 | "Pela hora" troca o tema às 18h e às 6h em todos os programas do Orla e na moldura | `appearance`, `shell_preferences_theme_by_the_hour` | Atendido |
| R6 | Áreas criadas, renomeadas, ordenadas e removidas mudam no KWin. As janelas de uma área removida continuam abertas | `shell_settings_desktops` | Atendido |
| R7 | Ao gravar um atalho, a ação antiga não dispara. Tecla em uso mostra qual ação a tem. `Esc` cancela. `Ctrl` com uma só tecla é recusado, porque pertence aos aplicativos | `shortcuts`, `shell_settings_new_keys` | Atendido |
| R8 | Restaurar devolve todos os atalhos originais. Os trocados continuam na sessão seguinte e aparecem nos menus | `shell_settings_new_keys` | Atendido |
| R9 | Navegador e terminal escolhidos abrem pela doca, pelos atalhos e por links. O padrão do GNOME não muda | `shell_settings_default_applications` | Atendido |
| R10 | Aplicativo marcado abre uma vez ao iniciar a sessão, e não de novo se só o shell reiniciar | `supervisor`, `shell_settings_opens_with_the_session` | Atendido |
| R11 | A busca encontra seções e ajustes sem depender de acento, leva até a linha e a destaca | `qml_settings` | Atendido |
| R12 | Tudo funciona só com o teclado, com foco visível e nomes acessíveis | `qml_settings` e revisão. Leitor de tela real não testado (ver Limitações) | Atendido, com ressalva |
| R13 | Abre uma só janela. Abrir de novo traz a existente à frente, na seção pedida | `shell_settings_opens_from_everywhere` | Atendido |
| R14 | Se o shell ou o KWin não responder, o ajuste afetado aparece indisponível, com o motivo. Falha ao gravar mantém o valor antigo e avisa | `shell_settings_without_the_shell`, `shell_settings_preferences_that_cannot_be_written` | Atendido |
| R15 | Funciona de 420 × 400 a 2560 × 1080 e em escalas de 100 a 200% | `shell_settings_sizes_and_scales`, `qml_settings`; capturas | Atendido |
| R16 | Arrastar um ícone da doca muda a ordem nos quatro lados da tela. Um clique comum continua abrindo o aplicativo | `shell_settings_dock_is_ordered_by_dragging`, `qml_shell` | Atendido |
| R17 | Memória, tempo de abertura e uso de processador em repouso registrados | Medições abaixo | Atendido |
| R18 | `tools/check.sh` completo e provas anteriores passando, sem resíduos, com o GNOME intacto | Resultado abaixo | Atendido |

## O que já foi medido

Rascunhos fora do repositório, em sessões KWin sem janela visível:

- **Vidro contínuo:** hoje a moldura desenha uma linha em volta do conteúdo. Sem ela, moldura e conteúdo têm cores idênticas nos dois lados da emenda, e a folha começa no mesmo ponto da captura 10 (406, 95).
- **Gravar atalhos:** com a biblioteca `KKeySequenceRecorder`, `Meta+T` foi capturado sem abrir o terminal. Fora da gravação, voltou a abrir.
- **Ordem das áreas:** a interface D-Bus do KWin cria, renomeia e remove, mas não ordena. O script do KWin ordena, e o Orla já tem um.
- **Navegador padrão:** um arquivo com o nome do ambiente (`orla-mimeapps.list`) valeu para programas GTK e KDE no Orla, e o GNOME continuou com o dele.
- **Ponteiro grande:** muda com a sessão aberta.

## Referência visual

`design/Ajustes.dc.html`, capturas 10, 11 e 17, e as classes `.side .nav .set .row .pick .mini .swatch .selb .keyb .face` de `design/orla-kit.css`.

Diferenças necessárias:

| Item | No protótipo | No Orla |
|---|---|---|
| Aplicativos | Lista fixa de 11 | Os instalados, com os fixados primeiro |
| Navegador e terminal padrão | Não existe | Grupo novo em Aplicativos, com os controles já existentes. `CLAUDE.md` pede essa escolha |
| Cor livre | Janela de cores do navegador | Diálogo do Orla, com controles já existentes e campo para o código da cor |
| Conta, no topo da lateral | Abre Contas | Só mostra nome e computador reais, até a Etapa 6 |
| Atalhos | `Alt` ou `Ctrl` | `Meta`, `Alt`, combinações de duas e teclas F, como na SPEC 0013 |

## Arquitetura

- **`apps/settings`:** programa separado, `orla-settings`. Se ele falhar, a sessão continua. As seções são descritas como dados, e as linhas usam os mesmos componentes; a busca lê a mesma descrição.
- **Preferências:** as novas entram em `orlarc`, com validação e valor padrão, como as atuais. O `Dark` de hoje vira a escolha de tema, sem perder a preferência salva.
- **Quem aplica:** o shell e a moldura já acompanham `orlarc`. Áreas de trabalho e "organizar agora" passam pela interface `org.orla.Shell`, que ganha só as ações necessárias.
- **Moldura:** reconhece os aplicativos do Orla pelo identificador e deixa de desenhar a linha em volta do conteúdo. Vale só para a aparência; não concede permissão alguma.
- **Atalhos:** o registro do KDE continua sendo a única fonte. A tabela sai do shell para uma biblioteca usada pelos dois.
- **Abrir ao iniciar:** arquivos padrão em `autostart`, marcados só para o Orla. O supervisor da sessão avisa o shell na primeira abertura, e o shell os abre. Os do sistema e do GNOME não são tocados nem executados.
- **Dependência nova na construção:** KGuiAddons, já instalado. Nada a instalar.

## Decisões pedidas

**1. Seções.** A divisão aprovada listava nove. Proponho incluir também Data e hora, Acessibilidade e Sobre.

| Alternativa | Avaliação |
|---|---|
| **A. Incluir as três (recomendada)** | Quase tudo que elas mostram já funciona. Deixa alto contraste e texto maior ao alcance de quem precisa |
| B. Só as nove | Parte um pouco menor; essas opções seguem sem tela |

**2. Tema "Do aparelho".** No protótipo, ele segue o tema do computador onde o navegador roda. No Orla, o próprio Orla é esse computador, e não há o que seguir.

| Alternativa | Avaliação |
|---|---|
| **A. Mostrar três cartões: Claro, Escuro e Pela hora (recomendada)** | Nenhuma opção sem efeito. Muda a composição da captura 11, de quatro para três cartões |
| B. Manter o quarto cartão, igual a Claro | Fiel à captura, mas promete algo que não acontece |

**3. Claro e escuro nos aplicativos externos.** Firefox e outros só acompanham o tema do Orla pelo serviço de portais.

| Alternativa | Avaliação |
|---|---|
| **A. Esperar a Etapa 6, com os outros portais (recomendada)** | Sem risco para o GNOME. Até lá, Firefox e outros não mudam quando você escolhe Escuro |
| B. Ligar já nesta parte | O tema chega aos aplicativos agora. Na sessão de teste, o serviço disputaria com o GNOME a pasta `/run/user/1000/doc`; exigiria isolar a sessão inteira antes |

## Riscos e recuperação

- **Preferência que deixa a sessão difícil de usar:** o modo seguro da Etapa 3 abre com os padrões, e os atalhos têm botão de restaurar.
- **Atalho perdido:** uma tecla que já pertence a outra ação é recusada, com o nome dessa ação. Nada é trocado sem a pessoa ver.
- **Arquivos compartilhados com o KDE:** o tamanho do ponteiro fica em `kcminputrc`, que o Plasma também lê. Na sessão de teste, a pasta é separada. A separação na sessão real entra na Etapa 6.
- **Privilégios:** o aplicativo não executa comandos digitados, não pede senha e não muda nada do sistema.
- **Retorno:** nada é instalado. Reverter o commit devolve os menus atuais; preferências desconhecidas são ignoradas. `tools/run-orla.sh --reset` começa um perfil novo.

## Plano

Cada passo começa pelos testes:

1. Preferências novas, migração do tema e estilos próprios.
2. Janela própria com vidro contínuo, navegação, busca e abertura única.
3. Controles que faltam: lista de opções, cartões, cores, diálogo e gravador de teclas.
4. Início, Estilos, Aparência, Papel de parede, Barra e Doca.
5. Áreas de trabalho, Janelas, Atalhos e Aplicativos.
6. Seções da decisão 1 e arrastar ícones da doca.
7. Comparação com o protótipo, escalas, falhas, medições e ADR 0008.
8. Repetição de todas as provas e demonstração, com a sessão aberta para você usar.

## Evidências e limitações

### Resultado das verificações (R18)

`tools/check.sh` em 2026-12-23: **todas as 16 verificações passam**, em cerca de 10 minutos, nas versões de desenvolvimento, entrega e sanitizers. São 114 testes em cada uma, 92 deles em sessões KWin próprias.

Provas 0001 a 0010 repetidas: 9 projetos com `ctest` e 20 conjuntos de integração, todos passando.

Máquina comparada com o estado registrado antes desta parte: processos do GNOME, preferências do GNOME, arquivos do KDE, serviços e soquetes idênticos. Nenhum processo ou perfil de teste restou, e nada foi instalado.

### Medições (R17)

Um monitor simulado de 1440 × 900, na RTX 4060 Ti, versão de entrega, com `python3 tests/shell/measure_settings.py release`:

| Medida | Valor |
|---|---|
| Tempo até a janela aparecer | 0,50 s (de 0,35 a 0,56, em 8 aberturas) |
| Ir a outra seção, a pedido de outro programa | 0,03 s |
| Memória própria, só com a página Início | 73 a 127 MiB |
| Memória própria, depois de visitar todas as seções | 247 a 249 MiB, igual na segunda, terceira e quarta visitas |
| Processador em repouso | 0,0 a 0,2% de um núcleo |

As páginas visitadas ficam prontas na memória, e é daí que vem o aumento. Nenhuma seção pesa sozinha: Doca, Aparência e Papel de parede somam cerca de 20 a 30 MiB cada, por causa das miniaturas. Fechar a janela encerra o programa e devolve tudo.

### Diferenças em relação ao protótipo

Além das previstas acima:

- **Três cartões de tema** (decisão 2A), portanto maiores que os quatro da captura 11.
- **O véu atrás dos diálogos** cobre o conteúdo da janela, mas não a barra de título, que pertence ao KWin.
- **Controle desativado:** o protótipo não tem esse desenho para listas de opções. Usa a mesma transparência dos outros controles desativados.
- **Relógio na doca lateral:** a hora diminui quando não cabe (segundos ou texto grande). No protótipo ela sai da doca.
- Fora isso, a posição e o tamanho de cada parte de todas as seções diferem no máximo 1 px.

### Problemas que os testes acharam

1. **Hora de 12 horas fora do cartão** da área de trabalho e da doca lateral, defeito da Etapa 3 que só aparecia agora, com a opção ao alcance. Corrigido como no protótipo, em duas linhas.
2. **Doca que ficava mais larga** ao passar da lateral para baixo com a sessão aberta. Corrigido.
3. **"Mostrar o nome das janelas" com a doca na lateral** cobria parte da janela. Agora a opção só age embaixo ou em cima, como a própria página informa.
4. **Clique direito num ícone da doca** deixou de abrir o menu quando o arrastar entrou. Corrigido antes da entrega.
5. **Conteúdo 5 px à direita** do lugar certo, porque a borda da moldura não era descontada. Corrigido.
6. **Ícone inexistente procurado por um instante** ao mudar a lista de aplicativos. Corrigido.

### Limitações

- Aplicativos externos não acompanham claro e escuro até a Etapa 6 (decisão 3A).
- **Leitor de tela real (Orca) não foi testado.** Nomes, papéis e ordem foram conferidos pela interface de acessibilidade do Qt.
- O ponteiro grande só chega a alguns programas quando eles são abertos de novo.
- Mudar o fuso horário do sistema com a sessão aberta não atualiza o relógio até o próximo início.
- Campos de texto não têm menu de botão direito; copiar e colar funcionam pelo teclado.
- Um programa que grave `orlarc` sem avisar, como um editor de texto, só tem efeito na sessão seguinte.
- Escolhas de desempenho e bateria não aparecem, porque ainda não há de onde ler esse estado (Etapa 5).
