# SPEC 0038 — O que foi copiado continua lá

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-24
- Etapa do roteiro: 8 (Distribuição e qualidade)
- Depende de: SPEC 0012 e 0037
- ADRs relacionados: 0007, 0010

## Problema e objetivo

No Wayland, o que alguém copia fica com o programa de onde veio, e some quando ele fecha. Quem copia um resultado na Calculadora, fecha a janela e cola nas Notas não cola nada. O GNOME e o Plasma resolvem isso, e quem vem deles vai estranhar.

## Escopo

1. O último conteúdo copiado volta à área de transferência quando o programa de origem termina.
2. Vale para texto, texto formatado, imagens e arquivos copiados ou recortados, em qualquer aplicativo.

**Fora do escopo:** histórico do que foi copiado, e a seleção do botão do meio. Nenhum dos dois está no design aprovado.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | Copiar, fechar o programa e colar em outro funciona com texto e com arquivos recortados | `clipboard_keeper`, `shell_clipboard_stays_after_the_program`, `SessionTest` na máquina virtual | Atendido |
| R2 | O que um programa marca como segredo nunca é guardado, nem o que havia antes dele volta | `clipboard_keeper` (`secret`) | Atendido |
| R3 | Nada é gravado em disco nem no registro do sistema | Só há cópia em memória; leitura do código | Atendido |
| R4 | Ler o que foi copiado nunca prende a interface | Programa separado do shell | Atendido |
| R5 | O programa termina junto com o shell | `shell_clipboard_ends_with_the_shell` | Atendido |
| R6 | `tools/check.sh` completo | Seção "Evidências" | Atendido |

## Decisões

| Tema | Decisão | Motivo |
|---|---|---|
| Onde fica | `orla-clipboard`, um programa sem janela, aberto pelo shell | Ler uma cópia espera por quem a fez. Uma imagem grande ou um programa travado pararia o shell |
| Biblioteca | `KSystemClipboard`, do KGuiAddons, já usado pelo Orla | Interface pública. Nenhum protocolo novo no código do Orla |
| Quando devolve | Só quando a área de transferência fica vazia | Enquanto o programa existe, é ele quem responde, com todos os formatos dele |
| O que guarda | Texto em todas as formas, nomes de arquivos, a marca de recortado e uma imagem | Um programa pode oferecer dezenas de formatos, e teria de escrever cada um |
| Tamanho | Até 64 MB por formato | O que passa disso continua só com o programa |
| Segredos | A marca `x-kde-passwordManagerHint`, que os gerenciadores de senhas usam | É o combinado entre os ambientes |

## Evidências

- `clipboard_keeper`: texto, texto formatado, arquivos, uma imagem entre várias, segredo, conteúdo vazio, desconhecido e grande demais.
- Sessão aninhada: um resultado da Calculadora colado nas Notas depois de ela fechar, e arquivos recortados numa janela de Arquivos já fechada, movidos por outra.
- Custo: 7,8 MB de memória e nenhum uso de processador em repouso.

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

## Limitações

- O protocolo não diz se um programa terminou ou se apenas esvaziou a área de transferência. Um gerenciador de senhas que não marca o segredo e depois o apaga verá o Orla devolvê-lo. O GNOME e o Plasma têm o mesmo limite.
- Se o shell cair, o que estava guardado se perde, a menos que o programa de origem continue aberto.
- Formatos próprios de um aplicativo, como os de uma planilha, voltam só como texto e imagem.
