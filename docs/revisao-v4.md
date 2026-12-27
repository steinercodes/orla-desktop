# Revisão v4 — desenvolvimento e engenharia

A v4 mantém a decisão arquitetural da v3 e o design original aprovado. Não é uma implementação concluída do ambiente gráfico.

## Alterações

- Desenvolvimento diretamente no CachyOS, em janela Wayland aninhada de KWin, preservando a sessão anfitriã.
- Prova inicial obrigatória: janela KWin vazia, seguida de cliente Qt/QML e depois shell Orla.
- Inicializador com pré-verificação, sessão D-Bus própria, diretórios XDG separados, socket exclusivo e sem alterações privilegiadas.
- Política obrigatória de engenharia: specs, critérios de aceite, ADRs, clean code, testes unitários, QML, contratos, integração gráfica, regressão visual, segurança e desempenho, CI e Definition of Done.
- Modelo de spec reutilizável e testes automatizados do inicializador com dependências falsas.
- Testes sensíveis exigem ambiente dedicado; VM não é requisito. Nenhuma alteração de serviços do host por padrão.

## Preservado

- Protótipo congelado e 33 referências visuais: nenhuma mudança de design.
- KWin sem fork, Qt 6/QML, C++, infraestrutura não visual madura; sem Plasma Shell.
- Nove aplicativos próprios e dois aplicativos externos: navegador Firefox e terminal Alacritty.
- Código fonte novo em inglês, documentação em português brasileiro.

## Validação

A integridade do pacote, sintaxe do script e testes do inicializador foram verificadas na geração do pacote. As provas usam comandos falsos e não validam o compositor nativo, a renderização ou a sessão CachyOS. A execução real depende do inventário, da aprovação e da primeira prova na máquina do desenvolvedor. Nenhum shell funcional, pacote de instalação ou login seguro foi entregue.
