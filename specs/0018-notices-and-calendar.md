# SPEC 0018 — Avisos, calendário e agenda

- Estado: implementada e verificada em 2026-12-23, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Etapa do roteiro: 5 (Painéis e serviços reais), parte 3 de 5
- Depende de: SPECs 0012 a 0017
- ADRs relacionados: 0006, 0008, 0010 e 0011

## Problema e objetivo

Nenhum aviso de aplicativo aparece no Orla, e o relógio da barra não abre nada. O objetivo é receber os avisos dos aplicativos reais e mostrá-los como no protótipo, com o painel "Calendário e avisos" e a agenda da área de trabalho.

## Escopo

**1. Servidor de avisos.** O padrão freedesktop (`org.freedesktop.Notifications`), que Firefox, GTK, Qt e `notify-send` já usam: título, texto, ícone, imagem, botões, urgência, substituição, tempo e fechamento.

**2. Cartões na tela.** Até três, no canto inferior direito, por 6,5 s.

**3. Painel "Calendário e avisos"**, aberto pelo botão da data, da hora e do sino: mês, feriados e dia escolhido de um lado; avisos de hoje e de antes do outro, com abrir, remover, marcar como lido, limpar e silenciar um aplicativo.

**4. Sino e contador** na ilha do meio, dentro do botão da data e da hora: uma pílula só, que acende inteira. No protótipo o sino é outro botão, na ilha da direita, para o mesmo painel; o proprietário pediu as duas mudanças em 2026-12-26, depois de usar o Orla.

**5. Não perturbe:** quadro no painel rápido, início das Configurações e seção Avisos. Os avisos chegam em silêncio e ficam guardados.

**6. Seção Avisos das Configurações:** Não perturbe, teste e a lista por aplicativo.

**7. Agenda na área de trabalho** ("A seguir"), com as próximas datas.

**8. Som do aviso** e avisos do próprio Orla: bateria fraca de um aparelho e rede que pede entrada pelo navegador.

**Fora do escopo**

- Aplicativo Avisos e eventos do Calendário: Etapa 7. Até lá, calendário e agenda mostram os feriados.
- Avisos na tela de bloqueio: Etapa 6. Quem guarda o histórico já separa nome do aplicativo e conteúdo.
- Avisos pelo portal, para aplicativos confinados: Etapa 6, com os outros portais.
- Sons da lixeira e do alarme no uso real: chegam com Arquivos e Relógio.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Painel, cartões, sino, agenda e seção Avisos iguais ao protótipo, até 1 px, nos seis estilos | `shell_drawing` (partes `cal` e `cards` nos seis estilos) e `qml_settings` | Atendido |
| R2 | Um aviso de aplicativo real aparece com título, texto, ícone e botões. Clicar abre o aplicativo certo, e o botão devolve a ação a ele | `shell_notices_chosen_action_goes_back`, `_click_leads_to_the_application`, `notices` (`ofNotifySend`); Qt e Firefox à mão | Atendido |
| R3 | Substituir, fechar pelo aplicativo, tempo próprio e urgência seguem o padrão. Um aviso urgente fica até ser dispensado | `notices` (`theStandard`, `replaces`, `withdraws`, `urgentOne`, `residentOne`) | Atendido |
| R4 | O cartão não rouba o teclado nem o clique das janelas. O tempo para enquanto o ponteiro está sobre ele | `shell_notices_time_on_the_screen` e `notices` (`staysWhileHeld`) | Atendido |
| R5 | Não perturbe e aplicativo silenciado: sem cartão nem som, e o aviso fica guardado. Só um aviso urgente do sistema passa | `shell_notices_quiet` e `notices` (`quiet`, `mutedSender`) | Atendido |
| R6 | O histórico continua depois de reiniciar o Orla, só a pessoa pode lê-lo, e "Limpar" o apaga do disco. Nenhum conteúdo vai para registros | `shell_notices_history` e `notices` (`history`, `damagedHistory`) | Atendido |
| R7 | Texto hostil não vira formatação, endereço clicável, arquivo aberto nem carga de rede. Avisos demais, imagem enorme ou texto longo não travam nem enchem a memória | `notices` (`plainText`, `strangePictures`, `many`), `qml_notices` (`hostileText`) e `shell_notices_flood` | Atendido |
| R8 | Mês, dia de hoje, semana que começa no domingo ou na segunda e feriados corretos, também na virada do dia com o painel aberto | `agenda`, com as datas de 2024 a 2040, e `qml_notices` (`weekAndTurnOfTheDay`) | Atendido |
| R9 | A agenda mostra as três próximas datas e pode ser escondida pelo menu e pelas Configurações | `shell_notices_agenda_on_the_desktop` e `qml_notices` (`agenda`) | Atendido |
| R10 | Bateria fraca de aparelho e rede que pede entrada geram um aviso cada, sem repetir | `own_notices` e `shell_notices_network_that_asks_for_entry` | Atendido |
| R11 | Só com o teclado, com foco visível, nomes acessíveis e o aviso anunciado a leitores de tela. Textos de 85 a 135% | `qml_notices` (`listByKeyboard`, `monthByKeyboard`, `sizesOfText`) e `shell_notices_calendar_by_keyboard` | Atendido |
| R12 | Se o nome do serviço já tiver dono, o Orla diz isso e não o toma | `shell_notices_another_server` e `notices` (`anotherServer`) | Atendido |
| R13 | Custo em repouso e memória registrados. `tools/check.sh` completo passando, sem resíduos | Tabela abaixo e execução em 2026-12-23 | Atendido |

## Decisões tomadas

| Assunto | Escolha | Alternativa recusada |
|---|---|---|
| Quem recebe os avisos | O shell, com um adaptador em `src/services` | Um processo separado: mais uma fronteira, sem ganho enquanto só o shell mostra avisos |
| Texto do aviso | Mostrado sem formatação. As marcas do padrão são retiradas | Interpretar marcas: abre caminho para imagem remota e endereço falso |
| Botões do aviso | Uma linha embaixo do texto, com os botões do Orla. O protótipo não os tem | Ignorá-los: aplicativos reais dependem deles |
| Histórico | Os 60 mais recentes, como no protótipo, num arquivo só da pessoa. Avisos marcados como passageiros não são guardados | Guardar tudo; ou nada, e perder avisos ao reiniciar |
| Não perturbe | Preferência do Orla. Urgentes só passam quando vêm do próprio Orla | Deixar qualquer aplicativo se declarar urgente |
| Feriados | A lista do protótipo, calculada para cada ano | `KHolidays`: na versão instalada, trata a Consciência Negra como data comemorativa e um feriado de São Paulo como nacional |
| Lista por aplicativo | Os que já enviaram algum aviso | Todos os instalados: dezenas de linhas sem uso |
| Lugar do sino | No botão da hora, a pedido do proprietário. `design/` continua intocado: `tests/visual/shell.js` põe o sino nele, na cópia que é medida, e o Orla é comparado com ela | Deixar o sino fora da comparação: um erro nele passaria sem aviso |

Nada precisa ser instalado.

## Riscos e recuperação

- **Aviso com conteúdo privado no disco:** arquivo com acesso só da pessoa, fora de registros, apagado por "Limpar".
- **Aplicativo que envia avisos sem parar:** limite de três cartões e de 60 guardados; o som toca no máximo uma vez por segundo.
- **Conflito com o GNOME:** a sessão aninhada tem barramento próprio, e os avisos do GNOME continuam com ele.

## Plano

1. Servidor: modelo, padrão, histórico e testes.
2. Cartões na tela e som.
3. Feriados, calendário e painel; sino e contador.
4. Não perturbe, seção Avisos e agenda.
5. Avisos do próprio Orla.
6. Falhas, medições e verificação completa.

## Evidências e limitações

`tools/check.sh` completo passou em 2026-12-23: três compilações, análise de C++ e QML, traduções e 190 testes em cada uma das versões de desenvolvimento, de entrega e com sanitizadores.

### Fidelidade (R1)

Mesmos dados no protótipo e no Orla, nos seis estilos. Lugar e tamanho com até 1 px de diferença: mês, dias, lista, cartões, sino, contador, agenda e seção Avisos. Capturas também conferidas no escuro, em alto contraste, com letra a 135%, sem vidro e com a doca vertical dos dois lados.

### Programas reais (R2)

`notify-send`, um programa GTK, um programa Qt com KNotifications e o Firefox, este sem acesso à rede. Em todos, o cartão apareceu e o clique ou o botão voltou ao programa. O Firefox minimizado voltou à frente.

### Medições (R13)

Versão de entrega, na RTX 4060 Ti, com `python3 tests/shell/measure_notices.py release`:

| Situação | Resultado |
|---|---|
| Parado, com e sem avisos | 0,0% de um núcleo |
| Memória própria do shell sem avisos | 231 MiB |
| Com 60 avisos guardados | 257 MiB |
| Depois de 25 e de 75 aberturas do painel | 336 e 342 MiB |
| Depois de mil e de três mil avisos seguidos | 381 e 382 MiB |
| Do atalho ao painel na tela | 130 a 180 ms |

### Diferenças em relação ao protótipo

- **Botões do aviso**, embaixo do texto. O protótipo não os tem.
- **Imagem enviada pelo programa** no lugar do ícone, com o ícone dele no canto.
- **"Silenciar"** no menu do aviso.
- **Por aplicativo** mostra só quem já enviou algum aviso.
- **O painel não sai da tela** quando a doca vertical está no alto. No protótipo, sai.
- **"Avisos indisponíveis"** quando outro programa atende o serviço.

### Problemas que os testes acharam

1. Mil avisos seguidos ocupavam 670 MB a mais e 9 s de processador. Agora são 70 MB e cerca de 3 s, sem crescer na repetição.
2. Depois de reiniciar, o histórico perdia trechos como `<b>` que faziam parte do texto. Corrigido.
3. Marcas no título eram retiradas, contra o padrão. Corrigido.
4. Ao remover um aviso pelo teclado, o foco se perdia. Agora vai para o seguinte.
5. O leitor de tela não dizia o dia da semana de cada data. Agora diz.
6. O painel saía pelo alto da tela com a doca vertical no alto. Corrigido também no painel rápido.
7. A soma das alturas de texto arredondadas afastava as listas longas do desenho. Corrigido com `TextColumn`.
8. Os testes de letra grande do painel rápido usavam 150%, que a preferência recusa. Agora usam 135%, o maior valor.

### Limitações

- Eventos do Calendário chegam na Etapa 7. Até lá, a agenda mostra os feriados nacionais e as datas do protótipo.
- Um programa pode se apresentar com o nome de outro. O padrão não permite conferir.
- Avisos na tela de bloqueio e de aplicativos confinados ficam para a Etapa 6.
- A bateria fraca e a rede que pede entrada só foram testadas com serviços simulados.
- O leitor de tela Orca foi usado nas Configurações, no menu, no painel rápido e nas Notas (SPEC 0037). Aqui, só a árvore de acessibilidade foi conferida.
