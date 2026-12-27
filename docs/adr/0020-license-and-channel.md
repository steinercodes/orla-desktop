# ADR 0020 — GPL e um repositório assinado

- Estado: licença aceita pelo proprietário em 2026-12-26; canal preparado, à espera da autorização para publicar
- Data: 2026-12-26
- Relacionados: SPEC 0041, ADRs 0002 e 0019

## Contexto

O proprietário quer que qualquer pessoa possa instalar o Orla. Sem licença, ninguém tem permissão para usar nem redistribuir. E o Orla tem três partes que só servem para a versão de KWin com que foram montadas, num sistema que se atualiza toda semana.

## Decisão

1. **GPL-3.0 ou posterior** para o Orla inteiro, inclusive as imagens. As fontes e um arquivo de protocolo do KDE mantêm as licenças deles.
2. **Repositório próprio do `pacman`, com pacotes e lista assinados**, como canal principal. O pacote chega pronto e se atualiza com o sistema.
3. **Montagem num Arch Linux limpo**, com os repositórios oficiais e as opções genéricas deles. O mesmo pacote serve para o Arch e para o CachyOS, que recompila as mesmas versões.
4. **As versões antigas ficam no repositório**, para que se possa voltar.

## Alternativas

- **Outras licenças.** Uma permissiva, como a MIT, não serviria para as partes que usam código do KWin, que é GPL-2.0 ou posterior. A GPL-2.0 sozinha não combina com a MPFR nem com o plugin do FFmpeg.
- **Só o AUR.** Cada pessoa compilaria por minutos a cada KWin novo, e teria de saber quando. Serve como segunda opção, para quem prefere montar, e exige antes um endereço público do código.
- **Arquivo avulso.** Sem atualização, a primeira troca de KWin deixaria a pessoa sem os cantos e a visão geral.
- **Instruções com `curl … | sudo sh`.** Mais curtas, e pedem confiança cega. O guia tem quatro passos, e a pessoa confere a chave.
- **Flatpak ou AppImage.** Um ambiente gráfico precisa de sessão, efeitos do KWin e serviços do sistema, que eles não alcançam.

## Consequências

- Alguém precisa montar e assinar de novo a cada KWin novo. Até lá a sessão abre sem essas partes.
- Quando o Arch recebe um KWin antes do CachyOS, ou o contrário, um dos dois fica nessa situação por algumas horas ou dias.
- Quem tem a chave secreta pode instalar qualquer coisa nos computadores das pessoas. Ela não fica no repositório do projeto nem num serviço sem proteção.
- Toda publicação leva junto o código-fonte correspondente, como a GPL pede.
