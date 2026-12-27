# SPEC 0042 — Publicação no GitHub

- Estado: preparada e verificada em 2026-12-26 fora do GitHub; a publicação aguarda o proprietário
- Data: 2026-12-26
- Etapa do roteiro: 8 (Distribuição e qualidade)
- Depende de: SPEC 0041
- ADRs relacionados: 0019, 0020

## Problema e objetivo

Em 2026-12-26 o proprietário aceitou publicar no GitHub, na conta pessoal dele, com o nome público "Orla Desktop" e o endereço `noreply` do serviço. O código tem de ir sem o histórico atual, e o pacote tem de ser remontado sempre que o KWin muda, sem depender de alguém lembrar.

## Escopo

1. **Cópia pública** do código, com histórico próprio e conferência de dados particulares.
2. **Montagem automática**: decide se há o que montar, monta, confere, assina e publica.
3. **Chave** em duas partes: a que manda, guardada, e a que assina, no GitHub.
4. **Página do projeto** para quem chega, e um guia separado para quem desenvolve.

**Fora do escopo:** enviar, criar o repositório, fazer a chave verdadeira e guardar os segredos. Cada um depende do proprietário. A verificação completa do projeto no GitHub também fica para depois: ela abre dezenas de sessões gráficas e não foi provada lá.

## Requisitos e critérios de aceite

| ID | Requisito observável | Teste/evidência | Estado |
|---|---|---|---|
| R1 | A cópia pública não tem o e-mail do proprietário, a pasta pessoal, endereços de sessões, o protótipo nem as capturas dele | `tools/public_copy.sh`, conferência | Atendido |
| R2 | Uma versão nova é montada, assinada e publicada | `test_workflow.py` | Atendido |
| R3 | Sem nada novo, nada é montado nem publicado | `test_workflow.py` | Atendido |
| R4 | Quando o pacote publicado não serve mais, a mesma versão é montada com outro número, e a anterior continua disponível, igual | `test_workflow.py` | Atendido |
| R5 | A parte que monta não recebe a chave nem o direito de publicar, e nada da chave aparece no que é escrito | `test_workflow.py`, `package.yml` | Atendido |
| R6 | O que a parte da chave que está no GitHub assina é aceito pelo `pacman` de quem aceitou a chave pública | `RepositoryTest` | Atendido |

## Decisões

| Assunto | Decisão | Motivo |
|---|---|---|
| Lugar dos pacotes | Arquivos de uma publicação chamada `x86_64` | Sem limite de tamanho no total, guarda as versões antigas e o `pacman` lê direto. O GitHub Pages teria de receber o site inteiro a cada vez e tem limite |
| Quando montar | O próprio `orla-fit`, com o pacote publicado instalado num sistema novo | É a mesma pergunta feita no computador das pessoas. Uma lista de versões seria outra regra a manter |
| O que montar | A última marca `v*` | O código de cada pacote publicado está sempre identificado, como a GPL pede |
| Ações de terceiros | Só três, do próprio GitHub, presas ao conteúdo exato | Uma marca pode mudar de conteúdo |
| Validade da chave | Sem fim | Uma chave vencida pararia as atualizações do sistema inteiro das pessoas. Pode ser retirada pela parte guardada |

## Riscos, segurança e recuperação

- **O GitHub passa a poder assinar pacotes.** É o preço da remontagem automática. A parte que está lá pode ser retirada, e *Required reviewers* devolve a decisão ao proprietário.
- **A troca de arquivos não é instantânea.** Quem atualizar nos poucos segundos em que a lista e a assinatura dela não combinam recebe um erro do `pacman` e tenta de novo.
- **Voltar:** apagar o repositório público tira tudo do ar, menos o que outras pessoas já copiaram.

## Evidências e limitações

**`tests/package/test_workflow.py`** lê o próprio `package.yml` e roda os passos dele em sistemas Arch descartáveis, com uma chave feita pelo mesmo script que o proprietário vai usar. Uma pasta fica no lugar do GitHub. Três dias são simulados: a primeira publicação, um dia sem nada novo e um KWin novo.

**`RepositoryTest`**, na máquina virtual: os comandos do guia com um repositório assinado só pela parte da chave que vai para o GitHub.

**`tools/public_copy.sh`**: 1.665 arquivos num commit só, em nome de "Orla Desktop". Também foram procurados endereços de rede e senhas: os que existem são dos testes e inventados. As capturas da página são da máquina virtual, com uma pessoa fictícia.

O arquivo do GitHub passou no `actionlint` 1.7.12, e as opções usadas foram conferidas na ajuda do `gh` 2.108. Os dois rodaram numa caixa isolada, sem instalar.

**Achados**

- O `repo-add` chama o `gpg` por conta própria e não aceita uma senha em arquivo. O script agora assina uma vez, e o agente guarda a senha enquanto o sistema descartável existir.
- A primeira versão da cópia pública levava uma pasta `referencias` vazia.
- A consulta diária exigia aceitar a chave só para examinar o pacote.

**Limitações**

- **Nada rodou no GitHub de verdade.** O contêiner, os segredos, o ambiente `packages` e as três ações dele só serão provados na primeira publicação.
- Trocar a chave exige que cada pessoa aceite a nova. Um pacote de chaves, como o das distribuições, resolveria isso e fica para quando houver público.
