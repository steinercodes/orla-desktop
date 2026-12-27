# Orla Desktop

Um ambiente gráfico para Linux, calmo e completo, feito em Qt 6 sobre o KWin. Barra, doca, visão geral, painel rápido, avisos, tela de bloqueio e nove aplicativos próprios, com o mesmo desenho e em português.

![A área de trabalho do Orla, com a barra, a doca e os widgets sobre uma praia vista de cima](docs/imagens/area-de-trabalho.jpg)

> **Versão alfa.** A sessão completa só foi usada em máquina virtual. Instale ao lado do ambiente que você já tem, e não no lugar dele.

## O que ele tem

- **Seis estilos** para a barra e a doca, seis cores de destaque, claro e escuro, e vidro de verdade, que se pode desligar.
- **Janelas** com encaixes, arranjos, alternador, visão geral e áreas de trabalho.
- **Painel rápido** com rede, Bluetooth, som, brilho, luz noturna, energia e mídia.
- **Aplicativos próprios:** Configurações, Arquivos, Avisos, Notas, Calculadora, Relógio, Calendário, Galeria e Mídia. O navegador e o terminal são os que você preferir.
- **Acesso:** tudo por teclado nas janelas do Orla, alto contraste, texto maior e menos movimento.
- **Uma apresentação** na primeira entrada, que ajuda a deixar tudo com a sua cara.

| ![Configurações](docs/imagens/configuracoes.jpg) | ![Boas-vindas](docs/imagens/boas-vindas.jpg) |
|---|---|
| Configurações | Boas-vindas |

## Instalar

No Arch Linux, no CachyOS e em outras derivadas em dia com os repositórios do Arch: [guia de instalação](docs/instalar.md). Leva quatro passos, não muda o ambiente que você usa, e sai com um comando.

O que mudou em cada versão está nas [novidades](docs/novidades.md). O que já foi testado, e o que falta, na [matriz de compatibilidade](docs/compatibilidade.md).

## Participar

- **Achou um defeito?** Abra uma *issue* com a versão (`pacman -Q orla-desktop kwin`), a placa de vídeo e o que você fez antes. Não inclua senhas nem arquivos pessoais.
- **Quer mexer no código?** Comece por [desenvolver o Orla](docs/desenvolvimento.md).

O Orla é desenvolvido com o Claude Code.

## Licença

GPL-3.0 ou posterior: [LICENSE](LICENSE). As fontes Onest e JetBrains Mono seguem a SIL OFL 1.1, e um arquivo de protocolo do KDE segue a LGPL-2.1 ou posterior. Origem de cada recurso em [recursos e licenças](docs/recursos-e-licencas.md).

O Orla não é um projeto do KDE, do Arch Linux nem do CachyOS.
