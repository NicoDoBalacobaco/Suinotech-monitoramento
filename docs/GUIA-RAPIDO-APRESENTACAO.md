# SuinoTech — Guia rápido para a apresentação

Tudo o que você precisa no dia da apresentação, sem consultar mais nada.

---

## ⏱ Roteiro de 15 minutos (slides + demonstração)

O limite é **15 minutos no total**. O roteiro soma cerca de 13min20s; a folga
é para trocas de apresentador e imprevistos. A fala de cada slide está nas
**anotações do PowerPoint**. Os slides de referências ficam depois do
"Obrigado" e não são apresentados.

| Bloco | Slides | Conteúdo | Tempo |
|---|---|---|---|
| 1 | 1 a 5 | Capa, contexto, problema, proposta, como foi feito | 2min50 |
| 2 | 6 a 11 | Como funciona, entrada e saída, peças, ligação, rede e Wi-Fi | 3min15 |
| 3 | 12 a 15 | Painel, histórico, testes, código aberto | 1min35 |
| Demonstração | 16 | VS Code e site ao vivo | 4min00 |
| 3 | 17 a 19 | O que resolve e o que falta, conclusão, obrigado | 1min40 |

**Se o tempo apertar:** corte primeiro o slide 9 (ligação) e encurte a
demonstração, pulando o item do alerta.

### Demonstração (4 minutos)

1. **VS Code:** mostre as pastas e o terminal com `npm start`. Lembre que o
   código é aberto (público no GitHub, licença MIT).
2. **Painel:** clique em "Simular entrada" e "Simular saída".
3. **Alerta:** rode o comando da seção "Mostrando o alerta de capacidade".
4. **Histórico:** filtre por baia e exporte o CSV.
5. **Sem internet:** se der tempo, desligue o Wi-Fi do computador e simule
   mais uma entrada. O sistema continua funcionando em `localhost`.

Se a demonstração falhar, volte aos slides 12 e 13, que mostram as telas reais.

---

## 📶 O que precisa de rede

| Situação | Precisa de quê |
|---|---|
| Sensores → Arduino → computador | Nada: fio e cabo USB |
| Gravar e ver tudo no computador do sistema | Nada: nem Wi-Fi nem internet |
| Abrir o painel no celular, tablet ou outro PC | Wi-Fi ou cabo de rede, na mesma rede do computador do sistema. Não precisa ter internet |
| Primeira instalação (`npm install`, baixar o projeto) | Internet, só uma vez |
| Suíno 3D, animações e fontes do site | Internet, opcional. Sem ela, o site usa foto e fontes do sistema |

**Limite importante:** o Arduino só conecta no computador do sistema, abrindo o
site por `localhost:3000`. Pelo IP da rede, o painel abre, mas o botão
"Conectar Arduino" fica desativado, porque o navegador só libera a porta USB
em `localhost` ou HTTPS.

### Mostrar no celular (opcional)

1. Deixe o computador e o celular na mesma rede Wi-Fi.
2. No computador, abra um terminal, rode `ipconfig` e anote o "Endereço IPv4"
   do adaptador **Wi-Fi** (ignore o de VPN, como o Radmin).
3. No celular, abra `http://ENDEREÇO-IPV4:3000`.
4. Se não abrir, é o Firewall do Windows: permita o Node.js em redes privadas.

Teste isso **antes do dia**, com o celular de verdade. Em rede da escola, o
Wi-Fi pode bloquear a comunicação entre aparelhos; um roteador de celular
resolve.

---

## Antes do dia (uma vez)

1. Na pasta `backend`, rode `npm install` (se ainda não rodou) e depois
   `npm test` — todos os testes devem aparecer com ✔.
2. Quer começar a apresentação com o painel zerado? Com o servidor
   **parado**, apague o arquivo `backend/database/dados.json`. Ele é
   recriado vazio na próxima vez que o servidor subir.

---

## ▶ Como iniciar

1. Abra o VSCode com a pasta `suinotech-monitoramento` aberta
   (File → Open Folder, se não abrir sozinho).
2. Abra o terminal: **Terminal → New Terminal**.
3. Digite:
   ```bash
   cd backend
   npm start
   ```
4. Espere aparecer:
   ```
   SuinoTech rodando em  http://localhost:3000
   ```
   **Não feche essa aba do terminal** — deixe rodando durante toda a
   apresentação.
5. Abra o **Google Chrome** (ou Edge) e acesse: `localhost:3000`

> **Sem internet?** O sistema funciona do mesmo jeito: painel, tempo real,
> histórico e exportação. Só o suíno 3D do topo vira uma foto e as
> animações ficam mais simples.

### Se for usar o Arduino de verdade
Na seção **Painel**, clique em **"Conectar Arduino (USB)"**, escolha a
porta do Arduino na janela que o Chrome mostrar, e pronto — os eventos dos
sensores aparecem no site em tempo real.

### Se NÃO for usar o Arduino (só demonstrar o site)
Abra um **segundo terminal** (ícone "+" no painel do terminal) e rode:
```bash
cd backend
npm run simulate
```
Isso gera eventos automáticos a cada poucos segundos — ótimo para deixar
rodando enquanto vocês explicam o projeto. Também dá para usar os botões
**"Simular entrada"** / **"Simular saída"** do painel, manualmente.

### Mostrando o alerta de capacidade (caso de teste CT07)
O alerta de **atenção** aparece quando uma baia chega a 26 animais (85%)
e o **crítico** em 30. Com os botões ou o simulador isso demora, porque os
eventos se espalham pelas 4 baias. Para mostrar na hora, abra outro
terminal (com o servidor rodando) e cole no PowerShell:

```powershell
1..26 | % { Invoke-RestMethod -Method Post -Uri http://localhost:3000/api/eventos -ContentType application/json -Body '{"baia":"C","tipo":"entrada","origem":"demo"}' }
```

A baia C fica em atenção. Rode com `1..4` em vez de `1..26` para chegar
a 30 e mostrar o alerta crítico.

---

## ⏹ Como desligar (ao terminar)

1. Se o simulador estiver rodando (segundo terminal), clique nele e
   aperte **Ctrl+C**.
2. Clique no terminal principal (o que mostra "SuinoTech rodando...")
   e aperte **Ctrl+C**.
3. Pode fechar a aba do Chrome e o VSCode normalmente.

Não fica nenhum processo rodando "escondido": encerrados os dois terminais
com Ctrl+C, está tudo desligado.

---

## 🆘 Problemas rápidos

| Sintoma | Solução |
|---|---|
| `npm` não é reconhecido | Node.js não está instalado — baixe em nodejs.org (versão LTS), instale, feche e reabra o VSCode |
| Erro de "execução de scripts desabilitada" no PowerShell | Rode uma vez: `Set-ExecutionPolicy -Scope CurrentUser RemoteSigned` e confirme com **S** |
| Site não abre em localhost:3000 | Confira se o terminal ainda mostra o servidor rodando (sem erro vermelho) |
| Arduino não aparece na lista ao clicar em Conectar | Feche o Monitor Serial da Arduino IDE antes — só um programa pode usar a porta USB por vez |
| Botão "Conectar Arduino" desabilitado | Você está usando Firefox ou Safari — troque para Chrome ou Edge |
| Status mostra "evento(s) aguardando o servidor" | O servidor caiu: rode `npm start` de novo — os eventos guardados são enviados sozinhos |
| Excel abriu o CSV tudo numa coluna | Use o botão "Exportar CSV" do site (ele já sai no formato do Excel em português) |
