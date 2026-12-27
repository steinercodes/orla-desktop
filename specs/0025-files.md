# SPEC 0025 — Arquivos

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Etapa do roteiro: 7 (Aplicativos próprios), parte 1 de 9
- Depende de: SPECs 0011, 0014 e 0020
- ADRs relacionados: 0008 e 0018

## Problema e objetivo

O protótipo guarda pastas inventadas no navegador. O Orla precisa de um aplicativo que mostre e mude os arquivos de verdade, com o mesmo desenho, sem perder nada de ninguém: lixeira em vez de apagar, pergunta em caso de conflito e erro explicado.

## A Etapa 7 em partes

1. Arquivos (esta).
2. Arquivos no shell e no sistema: ícones da área de trabalho, lixeira na doca, busca no menu de aplicativos, menus dos aplicativos na barra, escolha de arquivos dos portais e as linhas que faltam em Configurações.
3. Avisos. 4. Notas e Calculadora. 5. Relógio. 6. Calendário. 7. Galeria. 8. Mídia.

## Escopo

1. **Navegar.** Locais, histórico, pasta acima, endereço por partes ou digitado, grade e lista, ordem, painel de informações e página inicial com os modificados há pouco.
2. **Mudar.** Criar, renomear no lugar, copiar, recortar, colar, duplicar, arrastar entre pastas e janelas, mover para a lixeira, restaurar, excluir de vez e esvaziar.
3. **Procurar** pelo nome, sem diferenciar acentos, a partir da pasta aberta.
4. **Dispositivos** removíveis, montados e retirados pelo serviço da SPEC 0020.
5. **Operações longas** em segundo plano, com andamento e cancelamento.
6. **Base comum** `src/files`, para as outras partes da etapa.

**Fora do escopo**

- Locais de rede, compactação, etiquetas e procurar dentro do conteúdo. O protótipo não tem.
- Desfazer.
- Mudar permissões e dono.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | A janela reproduz a composição do protótipo em 1440 × 900, em grade, lista, página inicial e lixeira | Medição ao lado do protótipo | Atendido |
| R2 | Mostra a pasta real e acompanha o que outro programa muda, em até 1 s | Teste com pasta de verdade, em diretório próprio | Atendido |
| R3 | Copiar, mover, duplicar, renomear e criar funcionam entre pastas e janelas, por menu, teclado e arrastar | Testes de serviço, QML e na sessão aninhada | Atendido |
| R4 | Nada é sobrescrito sem decisão. O conflito oferece manter os dois, substituir ou pular, uma vez ou para todos | Testes de serviço | Atendido |
| R5 | Excluir manda para a lixeira do freedesktop. Restaurar devolve ao lugar de origem. Apagar de vez sempre pergunta | Testes de serviço com lixeira própria | Atendido |
| R6 | Pasta dentro dela mesma, sem permissão, disco cheio, nome inválido, atalho quebrado ou origem que some: erro explicado, origem inteira | Testes de serviço, com disco pequeno de teste | Atendido |
| R7 | Copiar entre volumes só remove a origem depois do êxito. Cancelar não deixa a origem incompleta | Testes de serviço | Atendido |
| R8 | Operação longa mostra andamento, pode ser cancelada e termina mesmo com a janela fechada | Teste na sessão aninhada | Atendido |
| R9 | Copiar e colar arquivos funciona com programas GTK e KDE | Teste do conteúdo oferecido e recebido | Atendido |
| R10 | 10 000 itens abrem em até 1 s e a rolagem não monta mais do que está visível | Medição | Atendido |
| R11 | Miniaturas em segundo plano. Imagem corrompida ou enorme mostra o ícone comum | Testes de serviço | Atendido |
| R12 | Abrir usa o aplicativo padrão. Um arquivo executável nunca é executado por ser aberto | Teste com aplicativos inventados | Atendido |
| R13 | Uso completo por teclado, nomes acessíveis, texto de 85 a 135%, janela pequena, alto contraste e sem movimento | Testes QML | Atendido |
| R14 | `tools/check.sh` completo; computador e pasta pessoal do proprietário inalterados | Comparação antes e depois | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Motor | KIO Core: lista, cópia, lixeira e tamanho. As perguntas são telas do Orla | ADR 0018 |
| Conflito | O diálogo já vem em "Manter os dois", com o nome novo à vista | O protótipo sempre guarda os dois, sem perguntar. Em arquivos reais, a pessoa precisa poder substituir e juntar pastas |
| Nome repetido | "nome 2.txt", como no protótipo | Fidelidade |
| "Espaço usado" | O do volume da pasta pessoal | O protótipo soma o que inventou, contra um limite inventado |
| "Modificados há pouco" | Os cinco arquivos mudados por último nos seis locais, até três níveis abaixo, sem ocultos | Procurar em toda a pasta pessoal seria lento e mostraria arquivos de programas |
| Ordenar | Ganha "Mostrar ocultos", também por Ctrl+H | Sem isso, arquivos reais ficariam inacessíveis |
| Importar arquivos | Não existe | Era a entrada de arquivos do computador no navegador |
| Ícones | Pasta, texto, imagem, áudio e vídeo, os do desenho. O resto usa o de texto, com o tipo por extenso | O protótipo faz o mesmo. Ícones novos seriam outro desenho |
| Imagem como papel de parede | Com a Galeria | O protótipo leva ao mesmo ajuste |
| Tipos de arquivo | Nome próprio para os cinco do desenho; os outros, o nome do sistema em português | O sistema já tem esses nomes traduzidos |
| Andamento | No rodapé, depois de meio segundo | O protótipo não tem operações longas. O rodapé já mostra o que está acontecendo |
| Executáveis | Nunca executa. Scripts abrem como texto, e os demais perguntam com o que abrir | Um arquivo baixado não vira programa por um clique |
| Atalhos `.desktop` | Só os do sistema abrem o aplicativo, com nome e ícone. Os outros aparecem como arquivos de texto | Um arquivo pode fingir ser um aplicativo |
| Várias janelas | Um programa com várias janelas. Abrir de novo traz a última; "Nova janela" abre outra | É o que o protótipo faz |
| Arrastar | No mesmo disco move, como no protótipo. Para outro disco copia. Ctrl copia e Shift move | O que sai do computador precisa continuar nele |
| Renomear para um nome que já existe | Vira "nome 2.txt", à vista | O protótipo faz isso |
| Página inicial | Ganha "Na pasta pessoal", com o que não está nos seis locais | Sem isso, o resto da pasta pessoal ficaria fora do alcance |
| Tamanho da pasta pessoal e da lixeira | Não aparece nas informações | Somar tudo a cada visita leria o disco inteiro |
| Miniaturas de fora da pasta pessoal | Não são guardadas | Um disco removível não deixa imagens para trás |
| Lixeira | Mostra também os ocultos | Nada fica fora do que será apagado |
| Endereço sem espaço | As primeiras partes saem quando não cabe nem uma letra | O protótipo deixa a barra solta |
| Teclas a mais | Ctrl+L, Ctrl+N, Ctrl+Shift+N, Ctrl+H, F5, Alt+setas, Alt+Enter e os botões laterais do mouse | O costume dos gerenciadores de arquivos |
| Apagar de vez | Só na lixeira, ou por Shift+Delete, sempre com pergunta | O mesmo caminho do protótipo, mais o costume |

## Projeto

| Parte | O que faz |
|---|---|
| `src/files/folder_model` | A lista de uma pasta: ordem, filtro, seleção e mudanças de fora |
| `src/files/file_entry` | Um item: nome, tipo, tamanho, data e ícone |
| `src/files/file_operations` | Cópia, movimento, lixeira e exclusão, com andamento, perguntas e erros |
| `src/files/file_clipboard` | Copiar e recortar, nos formatos do KDE e do GNOME |
| `src/files/file_drag` | Arrastar: o que acontece em cada lugar |
| `src/files/file_opener` | Abrir com o aplicativo escolhido |
| `src/files/places` | Locais da pessoa e caminhos por extenso |
| `src/files/file_search`, `recent_files` | Procura em segundo plano |
| `src/files/thumbnails` | Miniaturas do freedesktop, guardadas onde os outros programas as acham |
| `src/files/file_preferences` | Visualização, ordem e as escolhas da página inicial |
| `apps/files` | `orla-files`: a janela, o histórico e a posição de cada item |

## Plano de testes

1. Unidade: nomes, ordem, filtros, caminhos, área de transferência.
2. Serviço: operações reais em diretórios temporários, com `HOME`, `XDG_DATA_HOME` e lixeira próprios. Disco cheio num volume pequeno montado só para o teste, sem privilégio.
3. QML: a janela inteira, por teclado e com o ponteiro.
4. Sessão aninhada: duas janelas, arrastar de verdade e mudanças de fora.
5. Medição ao lado do protótipo.

Nenhum teste toca a pasta pessoal ou a lixeira do proprietário.

## Evidências

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

**Fidelidade.** `tests/visual/make_files_reference.py` mede o protótipo em dez estados: página inicial, imagens em grade e em lista, documentos nas duas formas, uma imagem escolhida, uma pasta dentro de outra, lixeira, pasta vazia e busca. O teste da janela confere as posições a menos de 1 px.

**Medições**, na versão de entrega, em 1440 × 900 e sem outro programa em uso:

| O que | Medida |
|---|---|
| Abrir | 0,35 s (0,34 a 0,41) |
| Memória própria, com dez imagens | 88 MiB; 133 MiB com a parte das bibliotecas divididas |
| Processador em repouso | 0,0% |
| Abrir uma pasta com 10 mil arquivos | 0,13 a 0,19 s de um processador |
| Memória depois de cinco idas à pasta de 10 mil | 111 MiB, sem subir entre uma e outra |
| Quatro janelas abertas | 195 MiB |

**Problemas que os testes acharam**

- Soltar um arquivo na mesma pasta de onde ele saiu, dentro da mesma janela, abria a pergunta de conflito. Agora não faz nada.
- Entre dois programas, o Qt 6.12.1 entrega a lista de arquivos vazia, ou pela metade, quando o portal de documentos demora. O Orla lê antes a lista no formato do GNOME.
- Depois de mudar o tamanho da janela, o destaque do ponteiro ficava no item que estava ali antes.

## Limitações

- O Qt não começa a arrastar quando Ctrl é apertado entre o clique e o movimento. Antes do clique ou já arrastando, funciona.
- Quando os arquivos vêm arrastados de outro programa, o Orla não sabe quais teclas estão apertadas: no mesmo disco, move, se o outro programa permitir.
- Sair da sessão com uma cópia em andamento avisa e espera, mas a pessoa pode insistir. O que já foi copiado fica, e o arquivo do momento não é concluído.
- Ninguém avisa o que muda dentro de uma pasta que não está aberta. Os itens dela são recontados quando a pessoa volta à janela ou termina algo no Orla.
- Discos FAT e NTFS foram usados na máquina virtual (SPEC 0037), que mostrou dois defeitos, já corrigidos: a mensagem da lixeira num disco que não tem uma, e o que fazer quando o disco só aceita leitura. Um pendrive físico ainda não foi usado. O disco cheio foi testado com um volume de 3 MB na memória.
