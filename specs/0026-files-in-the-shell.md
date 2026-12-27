# SPEC 0026 — Arquivos na área de trabalho, na doca e na barra

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Etapa do roteiro: 7 (Aplicativos próprios), parte 2 de 9, primeira metade
- Depende de: SPECs 0012, 0013 e 0025
- ADRs relacionados: 0018

## Problema e objetivo

O aplicativo Arquivos existe, mas o shell ainda não sabe de arquivos: a área de trabalho é só o papel de parede, a doca não tem a lixeira, o menu de aplicativos só acha aplicativos, e a barra não tem os menus "Ir" e "Ajuda". O protótipo tem tudo isso.

A segunda metade desta parte, na SPEC 0027, cuida do sistema: a tela de escolha de arquivos dos portais, "mostrar na pasta" pedido por outros programas e as linhas que faltam em Configurações.

## Escopo

1. **Ícones na área de trabalho.** Os arquivos da pasta Área de trabalho, no monitor principal: posição, grade, seleção, laço, teclado, renomear no lugar, menus, arrastar e soltar.
2. **Lixeira na doca.** Cheia ou vazia, com a quantidade. Abre, recebe arquivos arrastados e pode ser esvaziada.
3. **Arquivos no menu de aplicativos.** Até sete, pelo nome, abaixo dos aplicativos.
4. **Menus da barra.** "Ir", "Ajuda" e o que faltava no menu do aplicativo e no da área de trabalho.
5. **Atalho** para abrir Arquivos, Super+E.
6. **Atalhos de aplicativos** na área de trabalho, criados pelo menu de cada um.
7. **Ajustes** de "Na área de trabalho": mostrar ícones, tamanho e alinhar à grade.

**Fora do escopo**

- Ícones em mais de um monitor. O protótipo tem um só.
- "Usar como papel de parede": com a Galeria, como na SPEC 0025.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Os ícones reproduzem o protótipo em 1440 × 900, nos três tamanhos: posição, nome, seleção e laço | `qml_desktop`, `test_design`: 24 combinações de estilo e tela e os três tamanhos, com até 1 px | Atendido |
| R2 | Aparecem os arquivos reais da pasta Área de trabalho, e o que outro programa muda ali aparece em até 1 s | `shell_desktop_names_and_questions` e `shell_desktop_drag` | Atendido |
| R3 | A posição escolhida fica guardada depois de reiniciar, renomear, mudar de tamanho e mudar de resolução. Dois ícones nunca se cobrem com a grade ligada | `icon_places`, com 19 casos, e `shell_desktop_primary_monitor` | Atendido |
| R4 | Abrir, copiar, recortar, colar, renomear, mover para a lixeira e ver propriedades funcionam por menu, teclado e ponteiro. Conflitos e erros perguntam, como em Arquivos | `qml_desktop` (`test_keyboard`, `test_nameIsWritten`, `test_newOnes`, `test_questions`) e `shell_desktop_names_and_questions` | Atendido |
| R5 | Arrastar funciona entre a área de trabalho, uma janela de Arquivos, uma pasta da própria área e a lixeira da doca | `shell_desktop_drag` | Atendido |
| R6 | A lixeira da doca mostra se está cheia e quantos itens tem, e esvazia só depois de perguntar | `qml_desktop` (`test_trash`) e `shell_desktop_drag` | Atendido |
| R7 | O menu de aplicativos mostra até sete arquivos em até 0,5 s, sem atrasar a lista de aplicativos | `qml_desktop` (`test_launcher`), `file_list` (`shortSearch`) e medição | Atendido |
| R8 | "Ir" abre cada local, e "Ajuda" os atalhos, o guia e o texto de boas-vindas. Os menus reproduzem o protótipo | `qml_desktop` (`test_menus`), `qml_shell` e `shell_desktop_opens_folders` | Atendido |
| R9 | Uma operação demorada começada na área de trabalho mostra andamento e pode ser cancelada | `qml_desktop` (`test_longWork`) e `shell_desktop_long_work`, com 100 mil arquivos | Atendido |
| R10 | Uso completo por teclado, nomes acessíveis, texto de 85 a 135%, alto contraste e sem movimento | `qml_desktop` (`test_keyboard`, `test_textFits`) e capturas no escuro, em alto contraste e nos seis estilos | Atendido |
| R11 | Uma área de trabalho com mil arquivos não atrasa o shell, e nenhum item some sem aviso | `qml_desktop` (`test_tooMany`) e `measure_desktop.py` | Atendido |
| R12 | `tools/check.sh` completo; computador e pasta pessoal do proprietário inalterados | Comparação antes e depois | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Quem mostra os ícones | O shell, na mesma superfície do papel de parede | Um programa a mais custaria perto de 85 MB só para isso. As operações já rodam em segundo plano no KIO |
| Peças comuns | Imagem, nome, menus, ponteiro, perguntas e avisos passam de Arquivos para `src/files`, e os dois usam as mesmas | Um comportamento só, testado uma vez |
| Perguntas | No diálogo do shell, sobre a tela inteira | É como no protótipo |
| Posições | Em `orla-iconsstaterc`, pelo nome do arquivo, na pasta de estado da pessoa | Não são uma preferência, e não vão nas cópias das preferências |
| Sem espaço para todos | A última posição vira "Mais 12 itens" e abre a pasta | No protótipo eles sairiam da tela |
| Soltar no lugar | Na própria área de trabalho, arrastar muda a posição. Com Ctrl, copia | Como no protótipo |
| Importar arquivos | Não existe | Como na SPEC 0025 |
| "Criar atalho na área de trabalho" | Um atalho para o aplicativo instalado | Só ele é confiável para abrir como aplicativo, e acompanha as atualizações |
| Andamento | O aviso de volume do protótipo, com o que está sendo feito, a porcentagem e um botão para cancelar | O protótipo não tem operações longas, e esse é o desenho dele para um valor que muda |
| Guia do Orla | Uma página instalada com o Orla, no navegador escolhido | No protótipo ele é uma página do navegador, que aqui é externo |
| Texto de boas-vindas | Uma cópia instalada, só para leitura | O Orla não cria arquivos na pasta de ninguém sem pedir |
| Mostrar a área de trabalho | O teclado vai para os ícones | Sem isso não haveria como chegar a eles sem o ponteiro |
| Menu sem janela | "Nova pasta", "Novo documento de texto" e "Papel de parede…" | É o do protótipo. "Estilo da área de trabalho…" continua no menu do fundo |

## Projeto

| Parte | O que faz |
|---|---|
| `src/files/qml` | As peças comuns a Arquivos e ao shell |
| `src/shell/icon_places` | Em que posição fica cada ícone |
| `src/shell/qml/DesktopIcons` | Os ícones, com ponteiro e teclado |
| `src/shell/qml/FileQuestions` | As perguntas de arquivos no diálogo do shell |
| `src/shell/qml/WorkWindow` | O andamento |
| `resources/help` | O guia e o texto de boas-vindas |

## Plano de testes

1. Unidade: posições, com pouca tela, muitos arquivos, renomeações e arquivos guardados inválidos.
2. QML: os ícones, a lixeira, a busca e os menus, por teclado e com o ponteiro.
3. Sessão aninhada: arrastar de verdade entre a área, uma janela e a doca; mudanças de fora; reinício do shell.
4. Medição ao lado do protótipo.

Nenhum teste toca a pasta pessoal ou a lixeira do proprietário.

## Evidências

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

**Medições**, na compilação de produto, em 1440 × 900, sem janela visível:

| O quê | Sem arquivos | 2 arquivos | 1.000 arquivos |
|---|---|---|---|
| Memória própria do shell no início | 210 a 247 MiB | 217 MiB | 254 MiB |
| Processador em repouso | 0,0 a 0,3% | 0,0% | 0,0% |
| Vinte arquivos que chegam e saem, em segundos de um processador | 0,05 a 0,07 | 0,04 a 0,06 | 0,05 a 0,09 |

- Depois de 60 rodadas com 30 arquivos que chegam e saem, a memória passou de 228 para 234 MiB, sem subir nas últimas 30.
- A busca do menu de aplicativos, numa pasta pessoal com 50 mil arquivos: 0,16 a 0,20 s depois da última letra, dos quais 0,15 s são a pausa de quem escreve.

**Diferenças do protótipo**

- Um nome longo no menu de aplicativos fica com pelo menos metade da linha, e o caminho dele é cortado antes.
- Mudar um ícone de lugar não empurra os outros: cada um fica onde a pessoa o deixou.
- Sem uma pasta de área de trabalho, "Nova pasta", "Novo documento de texto", "Colar" e "Criar atalho" aparecem desligados.
- Enquanto o Orla espera uma resposta sobre um conflito, o aviso de andamento sai da tela.

**Problemas que os testes acharam**

- Entre dois programas, o Qt 6.12.1 entrega vazia, ou pela metade, a lista de arquivos arrastados ou copiados quando o portal de documentos não responde a tempo. O Orla lê primeiro a lista no formato do GNOME, que não passa por ele.
- As linhas dos ícones ficavam de 1 a 3 px mais afastadas que no protótipo.
- O destaque do ponteiro ficava no ícone errado depois de renomear ou mudar a ordem.
- As posições recém-mudadas se perdiam se o monitor principal mudasse logo em seguida.
- Letras digitadas antes de Esc continuavam contando na busca pelo nome.

## Limitações

- O teclado chega à área de trabalho com o atalho "Mostrar a área de trabalho" ou quando nenhuma janela está aberta.
- Uma sessão aninhada aberta à mão mostra a área de trabalho real da pessoa. Com `tools/run-nested.sh --private-home`, ela tem uma pasta só dela.
