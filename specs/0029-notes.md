# SPEC 0029 — Notas

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-24
- Etapa do roteiro: 7 (Aplicativos próprios), parte 4 de 9
- Depende de: SPECs 0014, 0025 e 0026
- ADRs relacionados: 0009, 0018

## Problema e objetivo

Um arquivo `.txt` ou `.md` só abre em programas externos, e o Orla não tem onde escrever. Esta parte entrega o aplicativo Notas: escrever em arquivos de verdade sem nunca perder o que foi escrito.

## Escopo

1. **Aplicativo Notas** (`org.orla.Notes`), como em `design/Notas.dc.html`: lista de documentos com busca, nome editável, texto, localizar e trocar, tamanho da letra, menu "Mais opções" e rodapé.
2. **Salvamento sozinho**, atômico, com recuperação do que não pôde ser salvo e aviso quando outro programa muda o mesmo arquivo.
3. **Tipos**: `text/plain` e `text/markdown` abrem no Notas dentro do Orla.
4. **Menu dos campos de texto** (Desfazer, Recortar, Copiar, Colar, Selecionar tudo) em todo o Orla. Ele estava em aberto desde a SPEC 0011.

**Fora do escopo**: mostrar Markdown formatado, corretor ortográfico, imprimir e abas. O protótipo não tem nenhum deles.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | A janela reproduz a geometria e os textos do protótipo: normal, localizando, estreita e sem documento | Medição e comparação de capturas | Atendido |
| R2 | O que se escreve vai para o arquivo sozinho. O resto do arquivo fica byte a byte como era: marca de UTF-8, fins de linha, espaços especiais e permissões | Testes de unidade com arquivos reais | Atendido |
| R3 | Uma falha ao salvar é dita na janela, o texto fica guardado à parte e volta na próxima abertura | Testes de unidade e na sessão aninhada, com disco cheio e programa morto | Atendido |
| R4 | Uma mudança feita por outro programa aparece sozinha. Se havia texto ainda não salvo, a pessoa escolhe | Testes de unidade e QML | Atendido |
| R5 | O que não é texto, ou é grande demais, não abre e diz por quê. Outra codificação e arquivos só de leitura abrem sem poder mudar | Testes de unidade e QML | Atendido |
| R6 | A lista mostra os documentos de verdade, os mais recentes primeiro, e acompanha o disco. A busca olha nome e texto, sem acentos nem maiúsculas | Testes de unidade | Atendido |
| R7 | Dar outro nome, duplicar, mostrar na pasta, propriedades e lixeira funcionam, com os erros ditos | Testes QML e na sessão aninhada | Atendido |
| R8 | Localizar e trocar não diferenciam acentos nem maiúsculas, e "Trocar todos" se desfaz de uma vez | Testes de unidade e QML | Atendido |
| R9 | Abrir um arquivo que já está numa janela traz essa janela. Outro arquivo abre outra | Teste na sessão aninhada | Atendido |
| R10 | Tamanho da letra, letra de largura fixa e quebra de linhas ficam guardados | Testes de unidade e QML | Atendido |
| R11 | Uso completo por teclado, nomes acessíveis, texto de 85 a 135%, alto contraste e sem movimento | Testes QML | Atendido |
| R12 | Um texto de 1 MB abre e aceita escrita sem travar a janela | Medição | Atendido |
| R13 | Nada do que se escreve vai para um log | Inspeção e testes | Atendido |
| R14 | `tools/check.sh` completo; computador do proprietário inalterado | Comparação antes e depois | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Quais documentos a lista mostra | `.txt` e `.md` de "Documentos" e da área de trabalho, até três pastas abaixo, os 200 mais recentes, e o que está aberto, de onde for. Pastas de projetos (com `.git`) e escondidas ficam de fora | O protótipo mostra todos os textos do disco. Num computador de verdade isso traria milhares de arquivos de programas |
| Quando salvar | 600 ms depois da última tecla, como no protótipo, e ao trocar de documento, sair da janela ou fechá-la | É o comportamento aprovado |
| Como salvar | Arquivo temporário ao lado, gravado no disco e trocado pelo antigo de uma vez (`QSaveFile`) | Uma queda de energia deixa o texto antigo ou o novo, nunca metade |
| O que não pôde ser salvo | Fica em `~/.local/state/orla/notes`, só para a pessoa. Some quando o texto é salvo ou dispensado | Não se perde nada, e nenhum arquivo estranho aparece nas pastas |
| Texto guardado cujo arquivo sumiu | Na abertura seguinte, vai para "Documentos" com um aviso. Se a pasta também sumiu, só depois de sete dias | Ninguém saberia que ele existe. A pasta pode ser de um disco removível que volta |
| Texto guardado de um arquivo que existe | A nota abre só para ler até a pessoa escolher "Recuperar" ou "Dispensar" | Uma tecla antes disso guardaria o texto novo por cima do antigo |
| Pedido de encerrar (fim da sessão) | Os aplicativos do Orla fecham as janelas como a pessoa faria | O que foi escrito há menos de um segundo também é salvo |
| Limite de tamanho | 1 MB | Medido com o editor do Qt: com 3 MB cada tecla já passa de 200 ms |
| Outra codificação | Abre só para ler, com um botão para passar para UTF-8 | O escopo é UTF-8. Converter sem perguntar mudaria o arquivo |
| Abrir pela lista e abrir de fora | Pela lista, na mesma janela. De fora, na janela que já tem o arquivo ou em outra | Como no protótipo |
| Letra, largura fixa e quebra | Preferências do aplicativo, para todas as janelas | No protótipo valiam só até fechar |
| "Salvo" e "Salvando…" | Também o que deu errado, numa faixa sob o nome, com o que fazer | O protótipo não tem erros |

## Projeto

| Parte | O que faz |
|---|---|
| `apps/notes/text_file` | Lê e grava um arquivo de texto, com o que é preciso para devolvê-lo igual |
| `apps/notes/text_search` | Acha um texto sem diferenciar acentos nem maiúsculas |
| `apps/notes/note_document` | O documento aberto: salvamento, mudanças de fora, contagens e trocas |
| `apps/notes/note_drafts`, `note_rescue` | O que não pôde ser salvo, e a volta dele para os documentos |
| `apps/notes/note_list` | Os documentos da lista e a busca |
| `apps/notes/note_preferences` | O grupo `Notes` das preferências |
| `src/files/file_manager` | Pede ao gerenciador de arquivos da sessão para mostrar um arquivo, pelo nome padrão do freedesktop |
| `qml/Orla/TextArea.qml`, `FieldMenu.qml`, `PopupMenu.qml` | O campo de várias linhas e o menu dos campos |

Leitura, gravação e busca correm fora da linha da interface.

## Segurança e privacidade

- Só arquivos comuns são abertos. Dispositivos, canos e pastas são recusados antes da leitura.
- Um texto de outra pessoa é só texto: nada nele é interpretado, nem links.
- Os textos guardados à parte têm permissão só para a pessoa.
- Nomes de arquivos e textos não vão para logs.

## Plano de testes

1. Unidade: ida e volta de bytes, codificações, tamanhos, permissões, disco cheio, mudança de fora, recuperação, busca e trocas.
2. QML: a janela inteira por teclado e com o ponteiro, tamanhos de texto e comparação com o protótipo.
3. Sessão aninhada: abrir pelo Arquivos, duas janelas, mostrar na pasta, programa morto no meio.
4. Verificação completa e comparação do computador.

## Reversão

Reverter o commit e recompilar. Os arquivos da pessoa são texto comum.

## Evidências

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

**Fidelidade.** `tests/visual/make_notes_reference.py` mede o protótipo no estado normal, localizando, em janela estreita e sem documento. O teste da janela confere textos e posições a menos de 1 px.

**Medições**, na versão de entrega, em 1440 × 900 e sem outro programa em uso:

| Documento | Abrir | Memória própria | Repouso, com o cursor piscando | Cada tecla |
|---|---|---|---|---|
| Curto | 0,31 s (0,29 a 0,37) | 56 MiB | 0,7% | 5,2 ms |
| 99 kB | 0,34 s | 57 MiB | 0,8% | 6,3 a 7,7 ms |
| 999 kB | 0,56 s | 70 MiB | 0,8% | 14,2 a 20,7 ms |

**Problemas que os testes acharam**

- Num texto de 1 MB, o editor do Qt desenhava o documento inteiro a cada mudança: 411 MiB, 24% do processador em repouso e 166 ms por tecla. Ele passou a desenhar só a parte visível.
- Texto colado de outros programas trazia separadores de linha próprios do Qt, que iriam para o arquivo. Agora viram fins de linha comuns.

## Limitações

- Um arquivo com mais de um nome no disco (ligação física) passa a ser dois ao ser salvo, como em quase todos os editores.
