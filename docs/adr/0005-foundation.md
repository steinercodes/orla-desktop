# ADR 0005 — Base comum do Orla

- Estado: aceita pelo proprietário em 2026-12-22
- Data: 2026-12-22
- Origem: SPEC 0011

## Contexto

As provas da Etapa 1 são projetos separados, cada um com seus botões e medidas. Os programas do Orla precisam da mesma aparência, das mesmas preferências e do mesmo idioma, sem copiar código.

## Decisão

| Assunto | Decisão | Motivo |
|---|---|---|
| Cores e medidas | Ficam em `qml/Orla/Theme.qml`. A fonte é o CSS congelado, e um teste compara valor por valor | Uma segunda fonte, em JSON ou C++, poderia se afastar do protótipo sem ninguém notar |
| Módulo | `Orla` é uma biblioteca só, com fontes e ícones dentro. Programas precisam apenas do caminho dos módulos | Nada para instalar no sistema, nenhum arquivo solto que possa faltar |
| Provas da Etapa 1 | Continuam importando a pasta `qml/` direto, com a lista de tipos escrita à mão em `qml/Orla/qmldir`. A verificação compara as duas listas | Não reescrever provas já validadas |
| Controles | Feitos sobre `QtQuick.Templates` | Teclado e acessibilidade prontos, sem aparência de outro projeto |
| Tamanho do texto | `Label` monta o texto perto do dobro do tamanho e o desenha reduzido | O Qt arredonda a letra para pixels inteiros, e 13,5 px ficava 4% mais largo que no protótipo |
| Fontes | Arquivos oficiais Onest 2.001 e JetBrains Mono 2.211 no repositório | Decisão 1A da SPEC 0011 |
| Ícones | Cópias derivadas por `tools/derive_icons.py`, conferidas a cada verificação | O Qt ignora duas construções dos originais, que não podem mudar |
| Preferências | KConfig Core, arquivo `orlarc`, sem ler nem gravar as do KDE | Gravação atômica e aviso entre programas já prontos e mantidos |
| Idioma | Textos-fonte em inglês e tradução em `resources/translations/orla_pt_BR.ts`. O módulo carrega o português sempre | Regra do projeto. Como todo programa importa o módulo, nenhum pode esquecer a tradução |

## Consequências

- **KDE Frameworks 6.33 passa a ser a versão mínima**, por causa da função de gravar que informa se deu certo.
- Todos os textos do Orla ficam num arquivo só, embutido no módulo. Se ele crescer demais com os nove aplicativos, pode ser dividido por programa.
- **A sombra do Qt 6.12.1 perde memória.** Cada `RectangularShadow` destruída deixa cerca de 6,5 KiB para trás (medido: 10 mil sombras, 63 MiB). `LayeredShadow` cria as sombras uma vez e só muda os valores. Menus e diálogos da Etapa 3 devem ser reaproveitados, não recriados a cada abertura. Medir de novo a cada versão do Qt.
- Sem placa de vídeo com shaders, as sombras não aparecem; o resto funciona.
- A comparação de imagens depende do Firefox apenas para gerar as referências, que estão no repositório.

## Reversão

Tudo está no repositório; nada foi instalado. Reverter o commit basta. As preferências são um arquivo de texto, `orlarc`, que pode ser apagado: os valores voltam ao padrão.
