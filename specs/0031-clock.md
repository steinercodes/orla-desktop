# SPEC 0031 — Relógio

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-24
- Etapa do roteiro: 7 (Aplicativos próprios), parte 6 de 9
- Depende de: SPECs 0014, 0018 e 0028
- ADRs relacionados: 0008, 0011

## Problema e objetivo

O Orla mostra as horas na barra e na área de trabalho, mas não tem hora mundial, cronômetro nem temporizador. No protótipo os dois últimos continuam com a janela fechada. Aqui também precisam sobreviver ao fim do programa, à suspensão e a um reinício.

## Escopo

1. **Aplicativo Relógio** (`org.orla.Clock`), como em `design/Relogio.dc.html`: Horário, Cronômetro e Temporizador.
2. **Contagens que não dependem da janela**: o estado fica nas preferências, e a sessão toca quando o tempo acaba.
3. **Outra cidade**: além das 14 do protótipo, uma busca entre as cidades com fuso próprio, com os nomes em português.
4. **O relógio da área de trabalho** abre o aplicativo com um clique, como no protótipo.
5. **Troca de fuso**: os relógios do Orla acompanham na hora uma mudança do fuso do computador.

**Fora do escopo**: despertador, que o protótipo não tem, e acordar o computador suspenso para tocar.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | A janela reproduz a geometria e os textos do protótipo nas três abas, parada e contando, na janela pequena e na grande | Medição e comparação de capturas | Atendido |
| R2 | As horas das cidades são as do fuso de cada uma, com a diferença e "amanhã" ou "ontem", também com horário de verão e diferenças de meia hora | Testes de unidade | Atendido |
| R3 | Adicionar, buscar e remover cidades. A escolha volta na próxima abertura | Testes de unidade e QML | Atendido |
| R4 | O cronômetro e o temporizador continuam certos depois de fechar a janela, encerrar o programa, suspender, acertar a hora do computador e reiniciar | Testes de unidade com relógios simulados; sessão aninhada | Atendido |
| R5 | No fim do tempo a sessão toca e avisa uma só vez, também com a janela fechada, em Não perturbe e depois de o shell reiniciar | Testes de unidade e de sessão | Atendido |
| R6 | Um temporizador que acabou com a sessão fechada é avisado na entrada seguinte, com a hora em que acabou e sem o alarme | Testes de unidade | Atendido |
| R7 | O aviso e o relógio da área de trabalho abrem o aplicativo, o aviso na aba do temporizador | Sessão aninhada | Atendido |
| R8 | Voltas do cronômetro com a mais rápida e a mais lenta marcadas | Testes de unidade e QML | Atendido |
| R9 | Uso completo por teclado, nomes acessíveis, texto de 85 a 135%, alto contraste, sem movimento e economia | Testes QML | Atendido |
| R10 | Um relógio da barra e da área de trabalho acompanha a troca do fuso sem reiniciar | Teste de unidade | Atendido |
| R11 | Fechado, o aplicativo não gasta nada. Aberto e parado, menos de 2% de um processador | Medição, abaixo | Atendido |
| R12 | `tools/check.sh` completo; computador do proprietário inalterado | Comparação antes e depois | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Quem conta | Ninguém: guarda-se o momento em que a contagem começou. O shell só espera o fim | Sem serviço novo e sem processo parado. Sobrevive a qualquer programa |
| Que momento | O do relógio que conta desde a partida do computador, com o número dessa partida, e o da hora comum | Acertar a hora não muda a contagem, e a suspensão conta. Depois de reiniciar só a hora comum serve |
| Quem toca | O shell, com um aviso que fica na tela até ser visto, também em Não perturbe | A pessoa pediu por ele. No protótipo a tela mostra o aviso por alguns segundos |
| Som | O alarme do protótipo, com o volume e o interruptor dos sons do Orla | Já existe desde a SPEC 0016 |
| Fim com a sessão fechada | Aviso com a hora, sem alarme | Tocar tarde assusta e não ajuda |
| Cidades | As 14 do protótipo no menu e "Outra cidade…" com busca | Quem mora ou trabalha em outro lugar ficaria sem o seu |
| Nomes das cidades | ICU, que o Qt já usa e está instalada | O Qt só dá os nomes em inglês |
| Diferença com minutos | "+8 h 45" | O protótipo escreveria "+8,75 h" |
| Ponteiro dos segundos | Move-se 10 vezes por segundo | A olho é igual aos 60 do protótipo, porque cada passo tem menos de 1 px |
| Temporizador no fim | "terminou" | O protótipo diz "pausado" |
| Aba | Sempre Horário ao abrir | Como no protótipo |

## Projeto

| Parte | O que faz |
|---|---|
| `src/services/moment` | Um momento que se compara com outro apesar da suspensão, do acerto da hora e do reinício |
| `src/services/countdown`, `stopwatch` | O estado e os comandos do temporizador e do cronômetro, nos grupos `Timer` e `Stopwatch` |
| `src/services/countdown_bell` | No shell: espera o fim e avisa uma só vez |
| `src/settings/time_zone` | Diz quando o fuso do computador muda |
| `apps/clock/city_names`, `world_clock` | Os nomes e as horas das cidades, a escolha guardada no grupo `Clock` |
| `apps/clock/qml` | A janela |

## Segurança e privacidade

- As cidades e a contagem ficam só nas preferências desta conta.
- O que vem do arquivo é validado: um tempo impossível vira o padrão.
- O Relógio só lê o fuso do computador. Quem o muda são as Configurações do sistema.

## Plano de testes

1. Unidade: momentos com suspensão, acerto da hora e reinício; fim do tempo em cada caso; duas cópias do estado; fusos com datas fixas.
2. QML: as três abas por teclado e com o ponteiro, tamanhos e comparação com o protótipo.
3. Sessão aninhada: fechar a janela, esperar o aviso, abrir por ele; matar o shell no meio.
4. Verificação completa e comparação do computador.

## Reversão

Reverter o commit e recompilar. Só ficam linhas nas preferências.

## Evidências

Tudo em 2026-12-24, no computador do proprietário, com a sessão aninhada e serviços inventados.

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

### Fidelidade

`tests/visual/make_clock_reference.py` mede o protótipo em dez estados: Horário e Temporizador em três tamanhos de janela, o temporizador pausado, e o Cronômetro parado e com voltas no tamanho inicial, e com mais de uma hora na janela mínima. O teste da janela confere cada texto, botão, linha e símbolo a menos de 1 px, e o tamanho das letras. As capturas `clock*.png` de `build/dev/tests/shell/output` mostram o resultado na sessão.

### Medições

Versão de entrega, 1440 × 900, janela inicial, com movimento, sem outro programa em uso.

| O que | Medida |
|---|---|
| Abrir | 0,32 s (0,30 a 0,40, em oito vezes) |
| Memória própria | 54 MiB ao abrir; 63 MiB depois de usar o cronômetro e o temporizador |
| Memória na primeira abertura de todas | 108 a 118 MiB, enquanto a placa de vídeo ainda não tem os desenhos compilados em cache |
| Horário, com o ponteiro andando | 1,7% de um processador (três medições de 25 s) |
| Cronômetro correndo | 5,2% |
| Temporizador correndo | 2,0%; sem movimento, 0,5% |
| Cronômetro ou temporizador parado, e janela minimizada | 0,0% |

### Diferenças em relação ao protótipo

| Protótipo | Orla | Motivo |
|---|---|---|
| Em janela de até 600 px, o botão de remover uma cidade some; abaixo de 380 px, a própria hora | O botão aparece ao passar o ponteiro ou com o teclado, e a hora fica sempre | É um efeito não desejado da lista de Arquivos, que usa a mesma classe. Em repouso, a imagem é a aprovada |
| As abas passam da largura mínima da janela | Sem espaço, ficam sem os símbolos | Texto cortado |
| O tempo de uma hora passa da janela pequena | Os algarismos diminuem até caber | Texto cortado |
| Em janela baixa, o anel do temporizador fica cortado em cima | A página rola | Conteúdo inalcançável |
| Linha das voltas com 38,58 px | 39 px | Pixels inteiros, sem borrar o texto |
| Ponteiro a 60 quadros por segundo | 8 passos por segundo | Menos de 1 px por passo, e menos trabalho para o computador |

### Problemas que os testes acharam

1. Com as preferências vazias, o temporizador começava e parava no mesmo instante.
2. O aviso podia tocar antes de o shell estar pronto para o som.
3. Menus com mais linhas do que a janela comporta ficavam cortados. Agora todos os menus do Orla rolam, com teclado, roda e barra.
4. Os avisos do próprio Orla tinham sempre o sino. Agora têm o ícone do aplicativo a que levam.
5. Um atalho da Calculadora mostrado no Arquivos ficava sem ícone.
6. O ponteiro com 20 passos por segundo gastava 3,5% de um processador, e com 10 passos, 2,1%. Com 8 passos fica em 1,7%.
7. O GNOME também tem uma "Calculadora", e a busca do lançador abria uma ou outra ao acaso. Entre nomes iguais, agora vem primeiro o aplicativo do Orla.

## Limitações

- O computador suspenso não acorda para tocar. O aviso chega quando ele volta, com a hora em que o tempo acabou.
- A busca acha as cidades que dão nome a um fuso, cerca de 400, e os países delas. Quem procura outra cidade precisa saber de uma no mesmo fuso.
- A ICU chama alguns lugares por nomes pouco usados no Brasil, como "Chatnam".
- O alarme não foi ouvido num aparelho de som real. Os testes conferem o pedido de tocar e, à parte, a reprodução dos sons num servidor de áudio separado.
- Se a sessão não for do Orla, ninguém toca com a janela fechada. Com ela aberta, a própria janela avisa.
