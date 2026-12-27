# ADR 0008 — Aplicativos próprios e Configurações

- Estado: aceita pelo proprietário em 2026-12-23
- Data: 2026-12-23
- Origem: SPEC 0014

## Contexto

Configurações é o primeiro dos nove aplicativos próprios. O que for decidido aqui vale para os outros oito: como a janela se une à moldura, como o aplicativo abre, e como conversa com o shell, o KWin e os arquivos de preferência.

## Decisão

| Assunto | Decisão | Motivo |
|---|---|---|
| Base comum | Módulo `Orla.App` (`src/app`): janela, página, menu, diálogo, aviso e abertura única. Cada aplicativo é um programa em `apps/<nome>` | Uma falha fecha só aquele aplicativo. Os próximos começam com janela, teclado e temas prontos |
| Uma só janela | `KDBusService`, com o nome `org.orla.<Nome>` | Biblioteca madura. Abrir de novo traz a janela existente e muda a seção |
| Vidro contínuo | O aplicativo pinta o mesmo vidro da moldura até a borda. A moldura reconhece `org.orla.` e não desenha a linha em volta do conteúdo | O KWin separa moldura e conteúdo; sem isso, há uma emenda. O reconhecimento muda só o desenho e não dá permissão alguma |
| Páginas | Cada seção é uma lista de dados: título, linhas e controles | A busca lê a mesma lista, então todo ajuste é encontrável. Uma seção nova não precisa de tela nova |
| Preferências | Continuam em `orlarc`, validadas na leitura. Cada programa acompanha o arquivo e aplica a sua parte | Nenhum programa depende de outro estar aberto. Se a gravação falha, o valor antigo volta e a pessoa é avisada |
| Tema pela hora | Cada programa calcula, com a mesma classe (`ThemeHours`) | Não exige um serviço só para isso |
| Áreas de trabalho e "organizar" | Passam pelo shell, na interface D-Bus `org.orla.Shell` | Só o shell tem permissão para ver e mudar as áreas (ADR 0001) |
| Atalhos | A tabela saiu do shell para `src/shortcuts`. O registro do KDE continua sendo a única fonte | Shell e Configurações mostram sempre a mesma tecla |
| Gravar teclas | `KKeySequenceRecorder`, que pede ao KWin para não executar atalhos enquanto grava | É a única forma pública de receber `Meta+T` sem abrir o terminal |
| Abrir ao iniciar | Arquivos em `autostart` com `OnlyShowIn=Orla`. O supervisor avisa o shell na primeira abertura, e o shell os abre | O shell já abre aplicativos com segurança. Se só ele reiniciar, nada abre de novo |
| Navegador padrão | `orla-mimeapps.list`, do padrão freedesktop | Vale para links em qualquer aplicativo dentro do Orla. O GNOME continua com o dele |
| Terminal padrão | Preferência do Orla | Não existe um padrão entre ambientes |

## Consequências

- Entram KDBusAddons e KGuiAddons, já instalados.
- A moldura e o aplicativo precisam concordar sobre a largura da borda (5 px). Os dois valores têm teste.
- **O véu dos diálogos cobre só o conteúdo, não a barra de título**, porque a moldura pertence ao KWin.
- `org.orla.Shell` pode ser chamada por qualquer programa da sessão que não esteja isolado, como já ocorre com a interface do próprio KWin. Ela não abre programas nem recebe comandos, e os nomes têm tamanho limitado.
- **As interfaces internas ficam em uma conexão só delas** (acréscimo de 2026-12-24). O filtro do Flatpak libera a conexão inteira de quem tem um nome. Na mesma conexão dos avisos, qualquer aplicativo isolado que pode avisar alcançaria também o que é interno.
- O ponteiro grande fica em `kcminputrc`, que o Plasma também lê. A separação na sessão real é da Etapa 6.
- Aplicativos externos não acompanham claro e escuro até a Etapa 6.

## Alternativas recusadas

| Alternativa | Motivo |
|---|---|
| Aplicativos dentro do shell | Uma falha derrubaria barra e doca; o shell usaria mais memória sempre |
| Janela sem moldura do KWin, com título próprio | Perderia mover, redimensionar e encaixar do KWin, ou teria de refazê-los |
| Configurações falar direto com o KWin | Outra permissão privilegiada, para um programa bem maior que o shell |
| Serviço próprio para as preferências | Mais um processo, sem ganho sobre o aviso de mudança do KConfig |

## Reversão

Nada foi instalado. Reverter o commit devolve os menus e a janela provisória de estilos. As preferências novas são ignoradas pela versão antiga; o tema volta a ser claro se `Theme` tiver sido trocado aqui.

## Fontes

- Código do KDE Frameworks 6.33: KDBusAddons, KGuiAddons, KConfig
- Código do KWin 6.8.4 e do KDecoration3 6.8.4
- Especificações freedesktop: Desktop Entry, Autostart e MIME Applications Associations
