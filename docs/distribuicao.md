# Publicar o Orla

Para quem publica. Quem instala lê [instalar.md](instalar.md). Cada passo marcado com "publica" depende da autorização do proprietário.

## Como funciona

| Parte | Onde fica |
|---|---|
| Projeto completo, com o protótipo e o histórico | Só no computador do proprietário |
| Código público | `orla-desktop`, no GitHub, com um histórico próprio, em nome de "Orla Desktop" |
| Pacotes, lista e chave pública | Arquivos da publicação `x86_64` do mesmo repositório, que o `pacman` lê direto |
| Montagem e assinatura | `.github/workflows/package.yml`, nas máquinas do GitHub |

Todo dia, e a cada marca `v*`, o GitHub instala o pacote publicado num Arch Linux novo e pergunta se ele ainda serve (`orla-fit`). Se a versão é nova, ou se o KWin ou uma biblioteca mudou de número, ele monta, confere, assina e publica. Se não, termina sem fazer nada. Monta sempre a última marca, e nunca o que está no meio do caminho.

A montagem e a assinatura são separadas: quem monta não vê a chave nem pode publicar.

## A primeira vez

1. **Ter o programa `gh`** e entrar com a conta: `sudo pacman -S github-cli` e `gh auth login --scopes workflow`. Sem essa permissão a mais, o GitHub recusa o arquivo da montagem automática.
2. **Criar o repositório vazio e o ambiente dos segredos** (publica). Só o ramo `main` e as marcas `v*` alcançam o ambiente:

   ```bash
   gh repo create CONTA/orla-desktop --public
   gh api -X PUT repos/CONTA/orla-desktop/environments/packages \
       -F 'deployment_branch_policy[protected_branches]=false' -F 'deployment_branch_policy[custom_branch_policies]=true'
   gh api repos/CONTA/orla-desktop/environments/packages/deployment-branch-policies -f name=main -f type=branch
   gh api repos/CONTA/orla-desktop/environments/packages/deployment-branch-policies -f name='v*' -f type=tag
   ```

   Para aprovar cada publicação, marque também *Required reviewers* em *Settings → Environments*. Um KWin novo passa então a esperar por você.
3. **Fazer a chave e guardar os segredos.** O comando pede no terminal uma senha nova, só para isto, e a repetição:

   ```bash
   ORLA_KEY_MAIL=ENDERECO-NOREPLY ORLA_REPOSITORY=CONTA/orla-desktop packages/signing_key.sh new
   ```

   O GitHub recebe a senha e a parte da chave que só assina. A pasta `~/orla-signing-key` tem de ser copiada para um lugar seguro fora do computador, como um pendrive guardado. Sem ela não há como trocar a chave, e quem a tiver, com a senha, pode instalar qualquer coisa nos computadores das pessoas. Se a chave ficar pronta e o envio falhar, `packages/signing_key.sh give` repete só o envio.
4. **Preencher `docs/instalar.md`:** a conta, nos endereços, e a impressão digital da chave, nos dois lugares em que ela aparece. Os valores atuais são os verdadeiros, e só mudam se a conta ou a chave mudar.
5. **Enviar o código** (publica):

   ```bash
   ORLA_PUBLIC_MAIL=ENDERECO-NOREPLY tools/public_copy.sh ../orla-desktop-public "Orla Desktop 0.1.0"
   cd ../orla-desktop-public
   git remote add origin https://github.com/CONTA/orla-desktop.git
   git push -u origin main
   ```

6. **Marcar a versão** (publica os pacotes): `git tag v0.1.0` e `git push origin v0.1.0`, na cópia pública.
7. **Conferir como uma pessoa:** `ORLA_PUBLISHED=1 python3 tests/vm/test_vm.py PublishedTest` segue o guia numa máquina virtual limpa.

A opção *immutable releases* do GitHub tem de ficar desligada, porque a lista de pacotes muda a cada publicação.

## A cada versão

1. Mude o número em `CMakeLists.txt` e em `packages/orla-desktop/PKGBUILD`, e conte em [novidades.md](novidades.md) o que muda para as pessoas. Uma falha de segurança vem primeiro.
2. Prove tudo aqui:

   ```bash
   tools/check.sh
   packages/build.sh --clean
   ORLA_PACKAGE=ARQUIVO python3 tests/vm/test_vm.py
   python3 tests/package/test_workflow.py ARQUIVO
   ```

   Se algo mudou em `packages/` ou em `.github/`, rode o último também sem `ARQUIVO`: ele monta tudo de verdade.

3. Leve o código para a cópia pública com `tools/public_copy.sh`, envie e marque `vNÚMERO` (publica). Depois, confira com `PublishedTest`.

O `tools/public_copy.sh` faz um commit só, recusa-se a levar o e-mail particular, a pasta pessoal ou endereços de sessões, e não envia nada.

## Se algo der errado

- **O GitHub falhou antes de publicar:** ninguém recebeu nada, e a versão anterior continua valendo. Corrija aqui, repita as provas, faça outra cópia pública e marque `vNÚMERO-1`, depois `-2`. A montagem usa a última marca, e o pacote sai com o mesmo número. Não mova uma marca que já foi enviada.
- **Um pacote ruim foi publicado:** corrija e publique uma versão nova. As pessoas podem voltar à anterior, que continua lá.
- **A senha ou o segredo do GitHub vazou:** apague os segredos, retire o direito de assinar da parte vazada com a chave guardada, faça outra e avise as pessoas. Elas precisam aceitar a chave pública outra vez.
- **O GitHub parou de conferir:** ele desliga os horários de repositórios sem atividade por 60 dias. Abra *Actions* e ligue de novo.

## O que falta para uma versão para todos

- A sessão completa num computador de verdade: placas AMD, Intel e NVIDIA, suspensão, Wi-Fi, Bluetooth, brilho e vários monitores ([compatibilidade](compatibilidade.md)).
- Uma rodada com poucas pessoas, como versão alfa.

## Outro lugar que não o GitHub

`packages/build.sh --clean` e `packages/repository.sh IMPRESSAO-DIGITAL PASTA ARQUIVO` fazem o mesmo à mão. A pasta serve em qualquer servidor de arquivos com HTTPS.

## AUR, depois

O AUR recebe a receita, não o pacote. O `PKGBUILD` atual monta a partir da pasta do projeto. Para o AUR, `source` aponta para o arquivo da versão pública, com a soma de verificação.
