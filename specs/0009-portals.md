# SPEC 0009 — Portais

- Estado: validada pelo usuário em 2026-12-22; aprovada no mesmo dia, com autorização para criar telas próprias se fossem necessárias
- Responsável e data: Claude Code; 2026-12-22
- Etapa do roteiro: Etapa 1, prova "Portais"
- Depende de: SPECs 0001 a 0003 e 0008 (validadas)
- ADRs relacionados: ADR 0001; ADR 0003 (telas próprias de consentimento)

## Problema e objetivo

Portais são os serviços pelos quais um aplicativo pede ao ambiente para abrir um arquivo, capturar ou compartilhar a tela. O serviço central (`xdg-desktop-portal`) repassa cada pedido a um backend, que mostra a tela de escolha.

Descobrir quais backends instalados funcionam no KWin sem o Plasma Shell e provar dois caminhos: abrir e salvar arquivos, e capturar a tela só com consentimento, com recusa e interrupção.

## Escopo e fora de escopo

- No escopo: uma prova descartável em `tests/portals/`, com clientes de teste e a configuração de portais da sessão aninhada; ajustes em `tests/support/` para iniciar os serviços isolados; a matriz de interfaces e backends.
- Incluído em 2026-12-22, por autorização do usuário: telas próprias de permissão, captura e compartilhamento (R11 a R13).
- Fora do escopo: tela própria de arquivos (Etapa 7, com o aplicativo Arquivos), indicador na barra, chaveiro, impressão, notificações, controle remoto, aplicativo padrão para links e instalação de `orla-portals.conf` no sistema.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Os portais rodam só na sessão aninhada, com barramento, pasta de execução e PipeWire próprios. Os portais, o PipeWire e a pasta `/run/user/1000/doc` do GNOME não mudam | Donos dos serviços, montagem, socket e imagens, antes, durante e depois | Verificado |
| R2 | Matriz de todas as interfaces: backend, versão e resultado no KWin. A configuração só ativa interfaces testadas; as demais não aparecem para os aplicativos | Consulta aos serviços em execução; matriz abaixo | Verificado |
| R3 | Abrir um arquivo, vários e uma pasta; salvar; cancelar. O aplicativo recebe exatamente o que foi escolhido. Feito com os backends GTK e KDE, para comparar | 7 testes por backend, com teclado e mouse sintéticos | Verificado; diferenças abaixo |
| R4 | Um aplicativo isolado lê só o arquivo escolhido, e não os vizinhos na mesma pasta | Cliente isolado com `bwrap`, ao abrir e ao salvar | Verificado com identificação de teste; falta um Flatpak real |
| R5 | A captura de tela pede permissão. Recusada: nenhuma imagem é criada. Permitida: a imagem mostra a sessão aninhada | Conferência dos pixels e da pasta de destino | Verificado |
| R6 | O compartilhamento mostra a escolha de monitor ou janela. Recusado: nenhuma transmissão. Permitido: chegam quadros reais, só da fonte escolhida | Quadros recebidos pelo PipeWire, com outra janela por cima | Verificado |
| R7 | O compartilhamento termina pelo comando do usuário, pelo aplicativo e pela queda dele. Permissão revogada volta a perguntar. Nenhuma transmissão restante após 20 ciclos | Lista de transmissões do PipeWire isolado | Verificado; 20 ciclos |
| R8 | Backend ausente ou encerrado em uso: o aplicativo recebe erro, sem travar, e as janelas continuam | Backend ausente, backend e PipeWire encerrados à força | Verificado |
| R9 | O Firefox abre um arquivo e compartilha uma janela por esses portais | Firefox 162.0.1, página local e perfil descartável | Verificado |
| R11 | Telas próprias de permissão, captura e compartilhamento com as medidas do diálogo do protótipo, em tema claro e escuro, alto contraste, sem animação e texto a 135%. Uso completo por teclado e nomes acessíveis | Medição ao lado do protótipo, em 5 telas e escalas, e testes QML | Verificado; ressalva de 0,5 px no texto |
| R12 | Consentimento restrito: nada selecionado, foco em "Cancelar", nada lembrado, `Esc` não grava recusa, e programa não identificado é perguntado a cada captura. Funciona em sessão que não se declara `KDE` | Testes de lógica e integração | Verificado, com ressalva: a resposta à captura de um programa identificado é guardada pelo serviço central |
| R13 | Enquanto a tela é compartilhada, um aviso mostra quem a vê e o quê, com o comando de encerrar, inclusive sobre tela cheia | Captura e clique sintético | Verificado |
| R10 | Encerramento sem resíduos, GNOME intacto e provas anteriores sem regressão | Mesmas comparações das specs anteriores | Verificado |

## Referência visual e estados

O protótipo não tem telas de escolha de arquivo, captura ou compartilhamento.

- **Consentimento:** usa os padrões aprovados que já existem no protótipo: diálogo (`.veil` e `.dlg`), botões (`.btn`), linhas de seleção (`.nav`) e aviso (`.tn`), em `design/orla-kit.css` e `design/Main.dc.html`. Só o texto e a combinação são novos.
- **Arquivos:** visual do GTK ou do KDE, o que `docs/arquitetura.md` permite durante as provas.

## Arquitetura e capacidades

Inventário de 2026-12-22. Tudo o que a prova usa já está instalado:

| Componente | Versão |
|---|---|
| `xdg-desktop-portal` | 1.22.2 |
| `xdg-desktop-portal-kde` | 6.8.4 |
| `xdg-desktop-portal-gtk` | 1.15.3 |
| `xdg-desktop-portal-gnome` (não será usado) | 51.0 |
| PipeWire / WirePlumber | 1.6.12 / 0.5.21 |

Fatos lidos no código dessas versões. A matriz medida está nas evidências:

| Interface | GTK | KDE |
|---|---|---|
| Arquivos | Sim | Sim |
| Captura e compartilhamento de tela | Não oferece | Sim, pelos recursos do KWin |
| Papel de parede | Não oferece | Anunciado, mas chama o Plasma Shell; não deve funcionar no Orla |
| Tema claro/escuro e destaque | Só claro/escuro, das preferências do GNOME | Ambos, do `kdeglobals`, compartilhado com o KDE |

- O backend do GNOME depende do compositor dele, portanto o do KDE é o único candidato para captura.
- O backend do KDE não exige o processo `plasmashell`, mas o pacote instala o `plasma-workspace` como dependência.
- Captura direta: o serviço central pergunta uma vez e guarda a resposta. Para programas não isolados que ele não consegue identificar, **uma única permissão vale para todos eles**.
- Durante o compartilhamento, o backend do KDE publica um ícone de bandeja com o comando de encerrar. O Orla ainda não tem bandeja: sem ela, **o usuário não veria que a tela está sendo compartilhada**. Por isso o aviso próprio (R13).

**Configuração.** Um arquivo de portais na pasta da sessão, com `default=none` e cada interface testada listada. O exemplo `modelos/orla-portals.conf` usava `default=gtk`, que ofereceria interfaces não verificadas; foi corrigido com os resultados.

**Isolamento.** Os serviços são iniciados um a um pelo teste, porque o barramento aninhado não os ativa sozinho. Eles recebem uma pasta de execução própria. O KWin recebe o endereço de um PipeWire próprio, com o perfil do WirePlumber que não acessa som, câmera nem Bluetooth. `tools/run-nested.sh` não muda.

**Aplicativo isolado.** Não há nenhum Flatpak instalado. O teste usa `bwrap` com uma identificação de Flatpak de teste, rotulada como tal. Ela não substitui um Flatpak real, que fica pendente para a Etapa 6.

**Compilação.** O backend próprio é um programa em C++ e QML, que reaproveita a lista de janelas da SPEC 0004 e o vidro da SPEC 0005. Clientes e testes de integração são em Python, com GLib e GStreamer já instalados.

## Riscos, segurança e recuperação

- **Pasta de documentos da sua sessão:** um segundo serviço de documentos na mesma pasta de execução disputaria `/run/user/1000/doc`. Os testes se recusam a iniciar portais sem a pasta própria.
- **Limpeza:** apagar a sessão com os documentos ainda montados apagaria os arquivos por trás deles. A pasta de execução fica fora da pasta da sessão, e a limpeza só prossegue após confirmar a desmontagem.
- **Seus arquivos:** as telas de arquivo abrem em uma pasta pessoal vazia da sessão. Elas ainda podem listar os discos do computador; nada é aberto neles, e confiro as imagens antes de guardá-las.
- **Destino das capturas:** o backend do KDE salva na pasta Imagens. O teste a aponta para dentro da sessão e verifica que `~/Imagens` não mudou.
- **Tela real:** só a sessão aninhada é capturada.
- **Limite conhecido:** programas não isolados podem capturar sem passar pelo portal (ADR 0001). O consentimento só é uma barreira para aplicativos isolados.
- Retorno: encerrar a sessão, remover `tests/portals/` e reverter os ajustes em `tests/support/`.

## Plano de testes

1. Testes do isolamento, escritos antes de iniciar qualquer portal: recusa sem pasta própria e limpeza segura.
2. Matriz de interfaces, com cada backend.
3. Integração sem janela visível: arquivos, captura, compartilhamento, recusa, interrupção e falhas.
4. Firefox com perfil descartável e página servida só em `127.0.0.1`.
5. Demonstração em janela para você: abrir um arquivo, recusar e permitir uma captura, compartilhar e encerrar.
6. Testes de lógica e de QML das telas próprias, escritos antes do código, e comparação com o diálogo do protótipo.
7. Repetição das provas 0001 a 0008.

**Critério de parada.** Se a captura não funcionar sem o Plasma Shell, ou se exigir contornar o consentimento, paro e apresento alternativas.

## Evidências e limitações

Medido em 2026-12-22. São 56 testes de integração, em 5 rodadas seguidas sem falha, e 5 programas de teste de lógica e QML. As provas 0001 a 0008 e os 19 testes do inicializador passam sem regressão. O estado do GNOME foi comparado antes e depois, sem diferença.

**Conclusão.** Os dois caminhos funcionam no KWin sem o Plasma Shell e sem a sessão se declarar `KDE`. Arquivos usam um backend já mantido. Captura e compartilhamento usam telas próprias, porque o backend do KDE só os oferece a uma sessão chamada `KDE` (ADR 0003).

**Matriz (R2).** Interfaces publicadas por cada backend, com a versão quando informada:

| Interface | GTK 1.15.3 | KDE 6.8.4 na sessão Orla | KDE 6.8.4 declarando `KDE` | Orla | Uso proposto |
|---|---|---|---|---|---|
| FileChooser | Sim | Sim | Sim | Não | GTK, testado |
| Access | Sim | Sim | Sim | Sim | Orla, testado |
| Screenshot | Não | Não | 2 | 2 | Orla, testado |
| ScreenCast | Não | Não | 6 | 6 | Orla, testado |
| RemoteDesktop, InputCapture, Clipboard | Não | Não | Sim | Não | Desligado |
| GlobalShortcuts, Background, Wallpaper | Não | Não | Sim | Não | Desligado; o papel de parede chama o Plasma Shell |
| Settings | Sim, só claro/escuro | Sim, do `kdeglobals` | Sim | Não | Desligado até a Etapa 4 |
| AppChooser, Print, Email, Account, DynamicLauncher, Inhibit | Sim | Sim | Sim | Não | Desligado; não testado |
| Notification, Lockdown | Sim | Não | Não | Não | Desligado; não testado |
| Usb | Não | Sim | Sim | Não | Desligado; não testado |

Mesmo com `default=none`, o serviço central oferece nove interfaces próprias: Camera, GameMode, Location, MemoryMonitor, NetworkMonitor, PowerProfileMonitor, ProxyResolver, Realtime e Trash. Não testei nenhuma delas.

**Arquivos (R3 e R4).** Um aplicativo isolado leu só o arquivo escolhido: os vizinhos e a pasta real não existem para ele. O que ele salvou apareceu na pasta real.

| | GTK | KDE na sessão Orla |
|---|---|---|
| Idioma | Todo em português | Escolha de pasta em um diálogo genérico do Qt, com partes em inglês |
| Tamanho em 1440 × 900 | 1203 × 972: passa da altura da tela, mas os botões ficam no topo | 816 × 546 |
| Cancelar com `Esc` | Informa "outro erro" (2) | Informa "cancelado" (1) |

O usuário aprovou o GTK até existir a tela própria de arquivos, na Etapa 7.

**Consentimento (R5, R12).**

- `Enter` logo ao abrir recusa, e teclas digitadas no primeiro meio segundo não permitem nada.
- Programas não identificados são perguntados a cada captura. `Esc` não grava recusa.
- Para um programa **identificado**, o serviço central guarda a resposta "Permitir" ou "Negar" para as próximas capturas. Revogada, ele volta a perguntar. O texto dele cita as "configurações de privacidade", que o Orla só terá com o aplicativo Configurações.
- Compartilhamento sempre pergunta.

**Compartilhamento (R6, R7, R13).**

- Compartilhar uma janela entrega só ela, mesmo coberta por outra. Fechar a janela encerra a transmissão.
- O aviso fica sobre a tela cheia, não tira o foco do teclado e tem o comando de encerrar.
- O KWin **não inclui na transmissão da tela as janelas do programa que a pediu**: quem assiste não vê o aviso nem as próximas perguntas. Consequência: o portal precisa ser um processo separado do shell. Se fosse o mesmo, a barra e a dock sumiriam da tela compartilhada.
- Aviso e transmissão pertencem ao mesmo processo: se ele cair, os dois acabam juntos.

**Aparência (R11).** Comparado com o diálogo real do protótipo, com o mesmo texto: painel e título ocupam os mesmos pixels, com as mesmas cores, nos temas claro e escuro. Os botões ficam 4 px mais largos, porque o Qt arredonda o texto de 13,5 px para 14. Isso vale para todos os componentes e será tratado no kit (Etapa 2).

**Defeito corrigido.** O aviso aparecia com altura zero na segunda exibição, um erro de protocolo que encerrava o backend. A altura agora tem um mínimo, e o teste de 20 ciclos cobre o caso.

**Modelo de configuração.** Com autorização do usuário, `modelos/orla-portals.conf` passou a `default=none`, com as quatro interfaces testadas. Continua sendo um exemplo, não instalado.

**Limitações.**

- Duas janelas com o mesmo título e aplicativo não se distinguem na lista. Miniaturas resolveriam.
- O compartilhamento é de uma fonte por vez, sem controle remoto nem som.
- Programas não isolados podem informar qualquer nome ao pedir, e podem capturar sem o portal (ADR 0001).
- `zkde_screencast_unstable_v1` pode mudar sem aviso; repetir os testes a cada atualização do KWin.

**Não testado:** Flatpak real, o registro de permissões compartilhado com GNOME e KDE em uma sessão real (Etapa 6), leitor de tela e vários monitores.

## Fontes

- https://flatpak.github.io/xdg-desktop-portal/docs/portals.conf.html
- https://github.com/flatpak/xdg-desktop-portal/tree/1.22.2
- https://download.kde.org/stable/plasma/6.8.4/
- https://github.com/KDE/kwin/tree/v6.8.4/src/plugins/screencast
