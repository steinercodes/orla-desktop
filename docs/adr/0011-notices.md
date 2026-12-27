# ADR 0011 — Avisos

- Estado: adotada em 2026-12-23, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Origem: SPEC 0018

## Contexto

Os aplicativos enviam avisos a um serviço da sessão, `org.freedesktop.Notifications`, que só um programa pode atender. O texto e a imagem vêm de qualquer programa e podem ser privados, longos demais ou malformados.

## Decisão

| Assunto | Decisão | Motivo |
|---|---|---|
| Quem atende | O shell, com um adaptador em `src/services` | Só ele mostra avisos. Um processo separado seria mais uma fronteira sem ganho |
| Nome já ocupado | O Orla não o toma e diz no painel que outro programa recebe os avisos | O projeto proíbe competir com um serviço existente |
| Texto | Sempre sem formatação. No corpo, as poucas marcas do padrão são retiradas; no título e nos botões, tudo aparece como foi escrito | O padrão só permite marcas no corpo. Interpretá-las abriria caminho para endereço falso e imagem remota |
| Imagem | Lida com limite de tamanho, só dos dados do aviso ou de um arquivo local, e nunca guardada em disco | Uma imagem enorme não pode encher a memória |
| Quem enviou | A entrada de aplicativo que ele informa ou, sem ela, o nome | O padrão não oferece prova de identidade. Por isso o nome do remetente aparece, mas não concede nada |
| Urgência | "Não perturbe" vale também para o que o aplicativo chama de urgente. Só um aviso urgente do Orla passa | Qualquer programa pode se dizer urgente |
| Excesso | Três cartões na tela, dez novos por segundo, 60 avisos guardados e um som por segundo | Mil avisos seguidos chegaram a ocupar 670 MB a mais; com o limite, 70 MB |
| Histórico | `notices.json` no estado da pessoa, com acesso só dela, gravado 1 s depois da última mudança | Continua depois de reiniciar e some do disco com "Limpar avisos" |
| Registros | Nenhum título nem texto de aviso vai para eles | Conteúdo privado |
| Teclado | Os cartões nunca o recebem. Os botões deles também estão no painel, que se usa inteiro pelo teclado | Um aviso não pode interromper quem escreve |
| Ativação | O clique entrega ao programa um código de ativação do Wayland | É como a janela dele vem para a frente sem roubar o foco |
| Feriados | Lista própria, do protótipo, calculada para cada ano | A do KDE instalada erra dois feriados brasileiros |

## Consequências

- Avisos na tela de bloqueio e pelo portal de aplicativos confinados usam este mesmo adaptador, na Etapa 6.
- O aplicativo Avisos e os eventos do Calendário, na Etapa 7, usam o mesmo histórico e a mesma agenda.
- Um programa pode usar o nome de outro. Sem um portal, nenhum ambiente consegue impedir isso.

## Alternativas recusadas

| Alternativa | Motivo |
|---|---|
| Processo separado para os avisos | Mais uma fronteira e mais memória, sem outro interessado |
| Guardar também as imagens | Mais dados privados no disco, por pouco ganho |
| Aceitar formatação | Risco sem necessidade |
| Um limite por programa | Um programa pode abrir várias conexões |

## Reversão

Reverter o commit devolve o relógio sem painel. O histórico fica em `$XDG_STATE_HOME/orla/notices.json` e pode ser apagado.

## Fontes

- Desktop Notifications Specification 1.2 e 1.3, freedesktop.org
- Código da `libnotify` instalada, do GIO (`gfdonotificationbackend`) e da KNotifications 6.33
