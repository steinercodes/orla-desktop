# ADR 0018 — Arquivos pelo KIO Core

- Estado: aceito sob a autorização de 2026-12-23, para revisão do proprietário
- Data: 2026-12-23
- Relacionados: SPEC 0025, ADR 0008

## Contexto

Mover e apagar arquivos de alguém é a parte mais perigosa do Orla. O freedesktop define a lixeira, inclusive em outros volumes, e uma cópia correta cuida de atalhos, permissões, datas, espaço, falhas no meio e conflitos.

## Decisão

Usar o KIO Core, que o Orla já carrega para abrir aplicativos: `KCoreDirLister`, `CopyJob`, `RestoreJob`, `EmptyTrashJob` e `DirectorySizeJob`. As perguntas chegam por `KIO::AskUserActionInterface`, uma interface pública sem telas, e o Orla responde com os próprios diálogos.

Ficam de fora `KIOWidgets` e `KIOFileWidgets`, que trazem telas do KDE, e por isso também o desfazer, que só existe ali.

As miniaturas são do Orla, no formato e no lugar do freedesktop. O programa do KDE que as faz vem no `kio-extras`, que só entraria no Orla por causa disso. Elas decodificam só imagens, com os leitores do Qt, com limite de memória e de tamanho.

## Alternativas

- **Só Qt.** Sobraria reescrever a lixeira, a cópia entre volumes e a recuperação de falhas.
- **GIO.** Maduro também, mas traria a GLib para dentro de cada aplicativo e uma segunda conversa sobre os mesmos arquivos.

## Consequências

- O KIO abre um processo por protocolo, como a lixeira. Ele termina sozinho.
- Mudanças feitas por programas do KDE aparecem na hora, porque o KIO avisa pelo barramento da sessão. As dos outros chegam pelo sistema de arquivos.
- O KIO escreve no diário o nome de cada arquivo copiado. Os aplicativos do Orla desligam essas mensagens.
- Uma pasta apagada e refeita por outro programa, como faz o `git`, sai do acompanhamento do KIO. O Orla percebe que é outra e lê de novo.
- Uma cópia continua depois que a janela fecha, mas não depois da sessão. Por isso sair, reiniciar e desligar esperam por ela, e a pessoa pode insistir.
- A configuração da lixeira é a do KDE, `ktrashrc`: limite por volume e o que fazer quando enche.
