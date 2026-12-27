# Revisão v3 — decisões e alterações


Histórico da v3. A política de desenvolvimento em VM foi substituída na v4 (docs/revisao-v4.md). As decisões visuais permanecem.
Esta é uma cópia revisada do pacote v2 para o Claude Code; o ZIP anterior permanece preservado.

## Decisões do proprietário

- Manter KWin + Wayland + Qt 6/QML e C++, sem visual KDE.
- Priorizar o caminho técnico mais seguro, reutilizando infraestrutura não visual consolidada.
- Preservar exatamente o visual aprovado no protótipo.
- Não desenvolver navegador nem terminal; os outros nove aplicativos permanecem no escopo.

## Alterações

- Política de dependências substitui proibição indiscriminada por reutilização seletiva. LayerShellQt é preferencial e APIs privadas são exceção justificada.
- Preservação binária dos arquivos em design/, referencias/ e dados originais. Capturas 25/32 e apps web correspondentes permanecem como referência histórica, não alvo nativo.
- Novo dados/native-profile.json separa escopo e padrões de segurança do protótipo. Firefox e Alacritty são sugestões configuráveis de aplicativos externos, não pré-requisitos já instalados.
- Vidro 62 preserva literalmente o visual aprovado; a opção 0 sólida permanece disponível e é fallback se blur não negociado, alto contraste ou economia. Não alterar padrão visual sem aprovação.
- Login/bloqueio: prioridade ao mecanismo mantido, sem manipulação própria de credenciais; escolha do gerenciador ainda depende de provas. Padrão nativo protege notificações, agenda e mídia no bloqueio.
- Portais por interface, backends maduros quando compatíveis, backend próprio apenas para lacunas justificadas.
- QML inicial renomeado para inglês e ajustado para alto contraste, cor personalizada, fallback de vidro e movimento reduzido. Recursos e valores visuais do modo normal preservados; qml/ é uma base não compilada/validada nesta revisão, não um produto pronto.
- Roteiro dividido em inventário, provas técnicas, primeira sessão, UI/serviços, apps e release; critérios de segurança, recuperação e testes de atualizações.
- Documentação de procedência e licenciamento, sem presumir licença dos ativos.

## Pendências explícitas

A instalação do CachyOS, APIs e protocolos presentes, Qt, KWin aninhado, decoração, greeter/bloqueio, dependências de portais, execução real de cada serviço e fidelidade de renderização devem ser comprovados na VM. Nenhuma aprovação desses itens é implícita no ZIP. A versão revisada não contém build do shell, nem altera a máquina.
