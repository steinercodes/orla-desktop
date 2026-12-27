# SPEC 0030 — Calculadora

- Estado: implementada e verificada em 2026-12-24, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-24
- Etapa do roteiro: 7 (Aplicativos próprios), parte 5 de 9
- Depende de: SPEC 0014
- ADRs relacionados: 0008

## Problema e objetivo

O Orla não tem calculadora. Esta parte entrega a do protótipo, com contas corretas: o cálculo do protótipo erra em casos comuns, porque usa os números de ponto flutuante do navegador e arredonda inteiros grandes.

## Escopo

1. **Aplicativo Calculadora** (`org.orla.Calculator`), como em `design/Calculadora.dc.html`: modos Padrão e Científica, resultado enquanto se digita, histórico e "Copiar resultado".
2. **Motor de cálculo próprio**, sem executar texto, com 256 bits de precisão.
3. **Colar uma conta** com `Ctrl V`.

**Fora do escopo**: unidades, moedas, variáveis, gráficos, radianos e memória (M+). O protótipo não tem nenhum deles.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | A janela reproduz a geometria e os textos do protótipo: os dois modos, histórico cheio e vazio, resultado longo, janela pequena e grande | Medição e comparação de capturas | Atendido. Os oito estados medidos ficam a até 1 px. Capturas em claro e escuro |
| R2 | Precedência, parênteses, porcentagem, potência, fatorial e multiplicação sem sinal como no protótipo | Testes de unidade | Atendido. Tabela de 100 contas |
| R3 | `0,1 + 0,2 − 0,3` dá 0; `1 ÷ 3 × 3` dá 1; `sen(180)` dá 0; inteiros até 15 algarismos aparecem inteiros | Testes de unidade | Atendido. Mesma tabela |
| R4 | Divisão por zero, conta incompleta, resultado indefinido e número grande demais são ditos em palavras. Nenhuma conta trava a janela | Testes de unidade, também com contas feitas ao acaso | Atendido. 20 mil contas e 20 mil textos ao acaso; a conta mais longa leva menos de 0,25 s |
| R5 | Todas as teclas do protótipo, do teclado e da janela, com as mesmas regras de escrita | Testes de unidade e QML | Atendido. 70 sequências de teclas; todas as teclas da janela |
| R6 | O histórico guarda as 30 últimas contas enquanto a janela está aberta, e um clique traz a conta de volta | Testes QML | Atendido. Com o mouse, com o teclado e com 30 contas |
| R7 | Copiar leva o resultado para outros programas. Colar aceita contas com vírgula ou ponto e recusa o que não é conta | Testes de unidade e QML | Atendido. 40 textos, e o resultado colado nas Notas em uma sessão real |
| R8 | O modo escolhido volta na próxima abertura | Teste de unidade | Atendido. Unidade, janela e sessão |
| R9 | Uso completo por teclado, nomes acessíveis, resultado dito ao leitor de tela, texto de 85 a 135%, alto contraste e sem movimento | Testes QML | Atendido, menos o leitor de tela Orca, que não foi ouvido neste aplicativo |
| R10 | `tools/check.sh` completo; computador do proprietário inalterado | Comparação antes e depois | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Aritmética | GNU MPFR 4.2 (LGPL-3.0-or-later), já instalada e mantida | Arredondamento correto, seno e cosseno exatos em graus e nenhuma dependência nova. Ponto flutuante comum erra em `0,1 + 0,2 − 0,3` |
| Interpretador | Próprio, sobre teclas e não sobre texto, com no máximo 200 símbolos | `docs/aplicativos.md` pede analisador seguro. A `libqalculate`, instalada, também executa comandos e lê arquivos |
| Resto de uma subtração | Um resto 10⁶⁰ vezes menor que os termos vira 0 | É o erro da representação, e apareceria como `−8,6e−78` |
| Algarismos na tela | 13, como no protótipo, mas um inteiro aparece com todos os seus, até 15. A partir de 10¹⁵ ou abaixo de 10⁻⁹, com expoente | O protótipo arredonda inteiros de 14 e 15 algarismos sem avisar |
| Continuar de um resultado | Usa o valor inteiro, não o que está na tela | `1 ÷ 3 =` e depois `× 3 =` dá 1 |
| Resultado seguido de um algarismo | Começa outra conta | Como no protótipo |
| Teclas sem sentido no lugar (como `%` sem número) | Nada acontece | No protótipo viram "Conta incompleta" |
| Modo | Guardado nas preferências | No protótipo volta sempre a Padrão |
| Histórico | Só na memória | Como no protótipo. São dados da pessoa e não há onde apagá-los |
| Colar | Aceito | O protótipo não trata. Uma calculadora que só copia seria estranha |
| Uma janela só | Sim | Como no protótipo |

## Projeto

| Parte | O que faz |
|---|---|
| `apps/calculator/real` | Um número com 256 bits e as funções, sobre a MPFR, e como ele é escrito |
| `apps/calculator/expression` | Os símbolos de uma conta, o texto e o valor dela |
| `apps/calculator/calculator` | As teclas, o resultado, o histórico, copiar e colar |
| `apps/calculator/calculator_preferences` | O modo, no grupo `Calculator` |
| `apps/calculator/qml` | A janela |

`Button` ganha tamanho de letra, raio e a variante clara `.kn` do protótipo.

## Segurança e privacidade

- Nada do que se digita ou cola é executado. Texto colado tem limite de tamanho e só vira os símbolos conhecidos.
- Nenhuma conta vai para o disco nem para logs.

## Plano de testes

1. Unidade: tabela de contas com resultados conhecidos, erros, teclas em sequência, texto colado e milhares de contas ao acaso com limite de tempo.
2. QML: a janela por teclado e com o ponteiro, tamanhos e comparação com o protótipo.
3. Sessão aninhada: abrir, calcular pelo teclado e colar o resultado em outro programa.
4. Verificação completa e comparação do computador.

## Reversão

Reverter o commit e recompilar. Só fica uma linha nas preferências.

## Evidências

Todas as verificações de `tools/check.sh` passaram em 2026-12-24: três compilações, análise de C++ e QML, traduções, 450 testes na versão de desenvolvimento, 450 na de entrega e 438 com sanitizadores, e 7 testes do pacote (o oitavo só roda com atualizações do sistema já baixadas). Na última execução, um teste da Galeria falhou só com sanitizadores, porque ele mesmo esperava pouco. Depois da correção dele, os 438 foram repetidos e passaram.

### Fidelidade

`tests/visual/make_calculator_reference.py` mede o protótipo no Firefox, em oito estados, inclusive a janela de 300 × 460 e a de 700 × 800. `qml_calculator_app` compara cada tecla e cada texto. As diferenças ficam em até 1 px.

### Medições

Versão de entrega, 1440 × 900, sessão aninhada:

| Medida | Valor |
|---|---|
| Abrir | 0,41 s (0,29 a 0,47) |
| Memória ao abrir | 51 MiB próprios, 58 com a parte compartilhada |
| Memória depois de 1.000 teclas | 78 MiB próprios, sem crescer depois |
| Parada | 0,0% de um processador |
| Cada tecla | 1 a 2 ms de processador |

### Diferenças em relação ao protótipo

- "⌫" é desenhado com o símbolo que o próprio design tem para isso, porque a letra não está nas fontes do Orla. "√", "π" e o "y" elevado vêm de uma fonte do sistema, como no protótipo.
- Letras maiores que o padrão diminuem o resultado só até caber: nenhum algarismo é cortado.
- `Enter` é sempre o resultado, também com o foco em uma tecla, como no protótipo. No botão "Histórico" e nas contas antigas, `Enter` aciona o que está em foco.

### Problemas que os testes acharam

- Depois de escolher uma conta antiga com o mouse, o teclado não escrevia mais.
- Um número colado grande demais (`1e999999999999`) deixava o resultado vazio.
- Números com o separador francês de milhar não eram aceitos.
- **Nas Notas**: as linhas coladas ficavam mais juntas do que as outras. Corrigido em `NoteDocument::keepSpacing`, com teste.

## Limitações

- Seno, cosseno e tangente usam graus, como no protótipo.
- O pacote precisará depender de uma fonte que tenha "√", "π" e "ʸ". Fica para a Etapa 8.
