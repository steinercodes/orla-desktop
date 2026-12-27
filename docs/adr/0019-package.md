# ADR 0019 — Um pacote que não prende o sistema

- Estado: aceito sob a autorização de 2026-12-23, para revisão do proprietário
- Data: 2026-12-24
- Relacionados: SPEC 0035, ADRs 0002, 0009 e 0014

## Contexto

O CachyOS se atualiza por inteiro e com frequência. O Orla tem três partes que rodam dentro do KWin e só servem para a versão com que foram construídas, e usa bibliotecas que mudam de número de tempos em tempos.

O `pacman` recusa uma atualização que quebre uma dependência declarada. Fixar versões protegeria o Orla e, em troca, impediria a atualização do sistema inteiro, com as correções de segurança dela, até alguém montar o Orla de novo.

## Decisão

1. **Um pacote só.** As partes compartilham bibliotecas próprias e não servem separadas.
2. **Nenhuma versão fixa.** Só o mínimo que o Orla exige, como `kwin>=6.8`.
3. **O sistema avisa em vez de impedir.** Um gancho do `pacman` compara, depois de cada atualização que importa, o número do KWin instalado com o da construção (desde a SPEC 0041, sem contar recompilações do mesmo número) e procura bibliotecas ausentes. Só escreve uma mensagem.
4. **A sessão explica o que falta.** Sem as partes do KWin, o Orla abre com a moldura comum e um aviso. Sem uma biblioteca, uma janela mínima diz qual é e oferece o terminal, uma nova tentativa e a saída.

## Alternativas

- **Dependências com número de biblioteca (`libicuuc.so=78`).** É a prática dos repositórios oficiais, onde tudo é reconstruído junto. Num pacote de fora, trava o sistema.
- **Reconstruir sozinho após a atualização, como faz o DKMS.** Compilar como administrador, sem a pessoa ver, por vários minutos. Fica para quando houver um repositório que entregue o Orla já reconstruído.
- **Vários pacotes, um por aplicativo.** Mais opções de instalação e muitas combinações por testar, sem ganho hoje.

## Consequências

- Depois de um KWin novo, os cantos e a visão geral ficam ausentes até o Orla ser montado de novo.
- A janela de recuperação depende só do Qt, do KConfig e do módulo visual do Orla. Se nem ela abrir, a sessão termina e a pessoa volta à tela de entrada.
