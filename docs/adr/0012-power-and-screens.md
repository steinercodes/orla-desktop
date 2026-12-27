# ADR 0012 — Energia e telas

- Estado: adotada em 2026-12-23, sob a autorização do proprietário para seguir até o fim; aguarda a revisão dele
- Data: 2026-12-23
- Origem: SPEC 0019

## Contexto

Desligar, reiniciar e suspender alcançam o computador inteiro, e o Orla é desenvolvido na máquina de trabalho do proprietário. Uma mudança errada de monitor pode deixar a pessoa sem imagem para desfazê-la.

## Decisão

| Assunto | Decisão | Motivo |
|---|---|---|
| Serviços | UPower, power-profiles-daemon e login1, direto pelo D-Bus | Já estão no sistema. Uma biblioteca a mais não reduziria risco |
| Trava de desenvolvimento | Uma ação de energia só sai com serviços simulados num barramento próprio ou numa sessão que se chame `Orla`. A de desenvolvimento se chama `OrlaDev` | Um engano desligaria a máquina de trabalho. A recusa é o padrão, não uma opção |
| Ordem | Pergunta, fechamento das janelas e só então o pedido ao login1 | Um programa com algo por salvar precisa poder perguntar |
| Janela que não fecha | Tudo para, e o Orla avisa. Pedir de novo segue assim mesmo | Quem decide perder trabalho é a pessoa |
| Programa que impede | Aparece com o motivo, e a pergunta não tem botão para continuar | O login1 recusaria o pedido, e ignorar o impedimento exige outra permissão |
| Modo de energia | O perfil do computador manda. A preferência `PowerSaving` o segue, para que cada programa do Orla tire o vidro e as animações | Só dois programas leem o serviço; os outros já leem as preferências |
| Quem muda as telas | O shell, por `org.orla.Displays`. As Configurações só pedem | Elas podem fechar ou cair com a tela ilegível, e a volta em 15 s precisa continuar |
| O que pergunta | Tudo que pode apagar ou distorcer a imagem. Trocar a posição ou a tela principal não pergunta | Pergunta sem risco ensina a confirmar sem ler |
| Posição | Uma lista em relação a outra tela, e o Orla junta as que ficariam separadas | O ponteiro não atravessa um vão |
| Apagar a tela | KIdleTime e DPMS do KWin | Respeita os vídeos e volta com qualquer entrada |

## Consequências

- Bloqueio automático, suspensão automática, botão de energia e tampa usam estas mesmas peças na Etapa 6.
- A guarda das configurações de tela é do KWin, no perfil da sessão.
- Se o próprio shell cair nos 15 segundos da pergunta, a tela fica como está. Ele reabre sozinho, e a mudança pode ser desfeita nas Configurações.
- Superfícies de um pixel não podem ser usadas: ao lado de uma tela com outra escala, o KWin alterna a escala delas sem parar. As reservas de borda têm 4 pixels.

## Alternativas recusadas

| Alternativa | Motivo |
|---|---|
| Chamar `systemctl` | Um comando a mais, sem motivo legível quando é recusado |
| PowerDevil | Traz a sessão do Plasma junto |
| Desenhar as telas para arrastar | O protótipo não tem esse controle. A lista resolve com o teclado também |
| Continuar apesar de um impedimento | Interromperia uma atualização do sistema |

## Reversão

Reverter o commit tira as ações, a bateria e as telas do Orla. O perfil de energia escolhido continua, porque o serviço o guarda: `powerprofilesctl set balanced` o devolve.

## Fontes

- Documentação de `org.freedesktop.login1`, do UPower 1.91 e do power-profiles-daemon 0.30
- Cabeçalhos instalados do libkscreen 6.8 e do KIdleTime 6.33
