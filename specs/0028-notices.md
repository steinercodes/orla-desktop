# SPEC 0028 — Avisos

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Etapa do roteiro: 7 (Aplicativos próprios), parte 3 de 9
- Depende de: SPECs 0015, 0014 e 0025
- ADRs relacionados: 0009

## Problema e objetivo

Os avisos guardados só aparecem no painel da barra. O protótipo tem também um aplicativo, com um filtro por aplicativo e o aviso de teste. E "Avisos guardados", em Configurações, ainda não existe. Esta parte entrega o aplicativo Avisos e essa linha.

## Escopo

1. **Aplicativo Avisos** (`org.orla.Notices`), como em `design/Avisos.dc.html` sem `compact`: título com a contagem, "Não perturbe", "Marcar tudo como lido", "Limpar avisos", filtro por aplicativo, lista em "Hoje" e "Antes", menu de cada aviso, "Enviar aviso de teste" e "Preferências".
2. **Uma só lista**: o painel e o aplicativo mostram a mesma, com as mesmas peças. Um aviso lido, removido ou respondido num deles muda no outro na hora.
3. **Configurações**: "Avisos guardados", com "Limpar", em "Arquivos e privacidade".

**Fora do escopo**: procurar no texto dos avisos e guardar mais do que os 60 últimos. O protótipo não tem nenhum dos dois.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | O aplicativo reproduz a geometria e os textos do protótipo, com e sem filtros, vazio e em "Não perturbe" | Medição e comparação de capturas | Atendido |
| R2 | Mostra os mesmos avisos do painel, com ícone, imagem e botões, e acompanha cada mudança sem ser reaberto | Testes de serviço e na sessão aninhada | Atendido |
| R3 | Abrir um aviso leva ao programa que o mandou, com o foco. Um aviso do Orla leva ao lugar onde se resolve | Teste na sessão aninhada | Atendido |
| R4 | O filtro mostra só um aplicativo e volta a "Todos" quando os avisos dele acabam | Testes de serviço e QML | Atendido |
| R5 | "Marcar como lido", "Silenciar", "Remover", "Marcar tudo como lido" e "Limpar" fazem o que dizem nos dois lugares | Testes de serviço e QML | Atendido |
| R6 | "Enviar aviso de teste" chega como qualquer outro, e em silêncio com "Não perturbe" | Teste na sessão aninhada | Atendido |
| R7 | Sem o shell, ou com outro programa recebendo os avisos, o aplicativo diz isso e se recupera sozinho | Teste de serviço | Atendido |
| R8 | "Avisos guardados", em Configurações, diz quantos são e apaga todos | Testes QML | Atendido |
| R9 | Uso completo por teclado, nomes acessíveis, texto de 85 a 135%, alto contraste e sem movimento | Testes QML | Atendido |
| R10 | Nenhum texto de aviso vai para um log. O painel continua como estava | Testes existentes do painel e inspeção | Atendido |
| R11 | `tools/check.sh` completo; computador do proprietário inalterado | Comparação antes e depois | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Dono da lista | O shell, como hoje. O aplicativo pede a lista e as ações pelo barramento da sessão | É ele que recebe os avisos. Dois donos do mesmo arquivo perderiam avisos |
| Quem pode pedir | Qualquer programa da conta que fale com o barramento. Um aplicativo isolado não alcança esse nome | O arquivo do histórico já está ao alcance desses mesmos programas. Restringir pelo nome do programa daria uma falsa segurança |
| Peças | O módulo `Orla.Notices`, usado pelo painel e pelo aplicativo | O protótipo usa um só componente |
| Ícone de quem mandou | O shell resolve e guarda com o aviso | O aplicativo não precisa ler a lista de programas instalados |
| Imagem de um aviso | O aplicativo pede uma a uma, só das que aparecem | Podem ser grandes, e quase nenhum aviso tem |
| Uma janela só | Sim | Como no protótipo |

## Projeto

| Parte | O que faz |
|---|---|
| `src/notices` (`Orla.Notices`) | As peças: cabeçalho, filtro, lista, linha, ícone, botões e as imagens dos avisos |
| `src/services/notice_source.h` | O que uma lista de avisos precisa oferecer às peças, dentro do shell ou fora dele |
| `src/services/notice_json` | Um aviso como texto, para o arquivo e para o barramento |
| `src/shell/notice_commands` | O que o shell oferece em `org.orla.Shell.Notices`: lista, imagem, ler, remover, abrir e responder |
| `src/services/shell_requests` | Os pedidos simples dos aplicativos ao shell, como abrir uma página de Configurações |
| `src/services/notice_book` | O outro lado: a mesma lista em outro processo, com o filtro |
| `apps/notices` | A janela |

## Segurança e privacidade

- Os textos já chegam limpos e limitados pelo servidor. O cliente confere os limites de novo, porque o nome do serviço pode ser tomado por outro programa.
- Quem abre um aviso pelo aplicativo dá ao programa dele só um sinal de foco daquela janela.
- O histórico continua num arquivo só da pessoa, e nada dele vai para logs.

## Plano de testes

1. Unidade: ida e volta de um aviso como texto, cliente e servidor num barramento privado, filtro, queda e volta do shell, respostas malformadas.
2. QML: a janela inteira por teclado e com o ponteiro, tamanhos de texto e comparação com o protótipo.
3. Sessão aninhada: avisos de um programa, abrir com foco, responder, silenciar e remover nos dois lugares.
4. Verificação completa e comparação do computador.

## Reversão

Reverter o commit e recompilar. O arquivo do histórico tem o mesmo formato, com um campo a mais que a versão anterior ignora.

## Evidências

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

**Fidelidade.** `tests/visual/make_notices_reference.py` mede o protótipo com e sem filtro, vazio e em "Não perturbe". O teste da janela confere textos e posições a menos de 1 px.

**Medições**, na versão de entrega, em 1440 × 900 e sem outro programa em uso: abre em 0,29 s (0,27 a 0,39), usa 50 MiB próprios, 86 MiB com a parte das bibliotecas divididas, e 0,0% do processador em repouso. Cada tecla custa 1,0 ms.

**Problemas que os testes acharam**

- Com a janela sem o foco, os textos secundários mudavam de cor, o que o protótipo não faz.
- O anel de foco dos filtros tinha cantos de outro raio.
- Depois de fechar o menu de um aviso, o foco não voltava para ele.

## Limitações

- Os avisos vivem no shell. Quando ele fecha, o aplicativo diz que não pode mostrá-los e espera por ele.
- Um aviso cujo programa já terminou continua na lista, mas os botões dele não têm mais quem responda. Um clique abre o aplicativo de novo.
