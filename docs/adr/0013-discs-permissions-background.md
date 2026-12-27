# ADR 0013 — Discos, permissões e programas em segundo plano

- Estado: adotada em 2026-12-23, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Origem: SPEC 0020

## Contexto

Os três assuntos têm soluções prontas ligadas à aparência de outro ambiente. O Orla precisa das regras de segurança delas sem a interface. E os testes não podem alcançar os discos nem o PAM do computador do proprietário.

## Decisão

| Assunto | Decisão | Motivo |
|---|---|---|
| Discos | UDisks2 direto pelo D-Bus, com o mesmo `ObjectTree` da rede e do Bluetooth | A Solid também lê os discos pelo udev, e um teste enxergaria os reais |
| Montar sozinho | Nunca. A pessoa escolhe "Abrir" | Um disco desconhecido não deve ser lido sem que alguém queira |
| Desligar ou ejetar | Desliga só o disco sozinho na caixa dele. Um cartão num leitor é ejetado | Desligar o leitor levaria junto os outros cartões |
| Permissões | O Orla expõe `org.freedesktop.PolicyKit1.AuthenticationAgent`. A `polkit-qt6` faz só a conversa sobre a senha | O agente pronto da biblioteca não diz qual pedido foi retirado. A interface é pública |
| Quem confere a senha | polkit e PAM do sistema. O Orla só a repassa | É a fronteira de segurança |
| Quem pode perguntar | Só a conexão que é dona do nome do polkit | Outro programa poderia pedir a senha com uma mensagem inventada |
| Outro agente na sessão | O Orla não o substitui. Registra no log e segue sem perguntar | O polkit aceita um agente por sessão, e a pessoa pode ter escolhido o outro |
| Desenvolvimento | O agente só se registra com serviços simulados ou numa sessão chamada `Orla` | Uma janela de desenvolvimento não pode responder pela sessão do computador |
| Programas em segundo plano | `StatusNotifierWatcher`, `Host` e o cliente de `com.canonical.dbusmenu` próprios, no shell | As bibliotecas prontas entregam `QMenu` ou itens do Plasma, com outra aparência |
| Onde eles aparecem | Uma linha no painel rápido, só quando há algum | O protótipo não tem ícones de terceiros na barra |
| Armazenamento | Medido só com a seção aberta, em segundo plano, sem guardar nada | A lista dos arquivos da pessoa é privada |

## Limites contra programas malformados

Títulos, mensagens e linhas de menu aparecem como texto simples e com tamanho máximo. São no máximo 40 programas, 60 linhas por menu e 10 pedidos de permissão em espera. Um ícone tem até 1024 px de lado, e a busca numa pasta de ícones para em 2000 itens ou 200 ms, o que vier primeiro.

## Consequências

- `polkit-qt6` e `udisks2` passam a ser dependências da sessão. Os dois já estão no sistema.
- O Orla é responsável pelo agente: a cada versão nova do polkit, os testes de `permissions` precisam rodar.
- A primeira autenticação real acontece na Etapa 6, na sessão instalada e com aprovação.

## Alternativas recusadas

| Alternativa | Motivo |
|---|---|
| Agente do KDE ou do GNOME | Traz a aparência de outro ambiente |
| Ícones na barra | Mudaria o desenho aprovado |
| Submenus lado a lado | Os menus do Orla têm um nível por vez. "Voltar" funciona igual no teclado e no toque |

## Reversão

Reverter o commit. Nada fica guardado. Discos continuam acessíveis pelo UDisks2, e os programas usam outro agente ou outra lista, se houver.

## Fontes

- Documentação do UDisks2 2.12, do polkit 128 e da StatusNotifierItem
- Descrição de `com.canonical.dbusmenu` e código da `libayatana-appindicator`
