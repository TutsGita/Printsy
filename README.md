<p align="center">
  <img src="docs/imagens/capa.png" alt="Printsy aberto sobre um pedido, com telefone escondido, texto destacado, seta e nota" width="100%">
</p>

<p align="center">
  <a href="https://github.com/TutsGita/Printsy/releases/latest"><img src="docs/imagens/baixar.png" alt="Baixar para Windows" width="240"></a>
</p>

<p align="center">
  <a href="https://github.com/TutsGita/Printsy/releases/latest"><img src="https://img.shields.io/github/v/release/TutsGita/Printsy?label=vers%C3%A3o&color=7340d9" alt="Versão"></a>
  <img src="https://img.shields.io/badge/Windows-10%20e%2011-555555" alt="Windows 10 e 11">
  <a href="LICENSE"><img src="https://img.shields.io/badge/licen%C3%A7a-MIT-555555" alt="Licença MIT"></a>
  <a href="https://github.com/TutsGita/Printsy/actions/workflows/testes.yml"><img src="https://github.com/TutsGita/Printsy/actions/workflows/testes.yml/badge.svg" alt="Testes"></a>
</p>

Aperte **Print Screen**, arraste a área, explique o que importa e cole onde quiser. Tudo na mesma tela, sem abrir outro programa.

<table>
  <tr>
    <td width="50%" valign="top">
      <img src="docs/imagens/esconder.png" alt="Telefone coberto por tarja e horário destacado em amarelo">
      <h3>Esconda e destaque</h3>
      Tarja ou blur nos dados pessoais. O marca-texto tinge o fundo e mantém a letra legível.
    </td>
    <td width="50%" valign="top">
      <img src="docs/imagens/passos.png" alt="Campos de um formulário numerados de 1 a 3">
      <h3>Monte um passo a passo</h3>
      Cada clique põe o próximo número. As setas acompanham o que você move.
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <img src="docs/imagens/cores.png" alt="Lupa mostrando o código da cor de uma cadeira">
      <h3>Pegue qualquer cor</h3>
      A lupa mostra o ponto exato e um clique copia o código.
    </td>
    <td width="50%" valign="top">
      <img src="docs/imagens/caderno.png" alt="Janela de envio ao Obsidian com assunto, legenda e cores">
      <h3>Guarde no Obsidian</h3>
      O print entra na nota do assunto, com legenda e cores, numa tabela organizada.
    </td>
  </tr>
</table>

Também copia o texto que está na imagem, fixa o print na tela, põe moldura e abre espaço em branco para anotar ao lado.

## Leve e reservado

- **Menos de 1 MB de memória** enquanto espera o Print Screen. O editor só abre na hora da captura.
- **Sem internet, sem conta e sem anúncio.** Nenhum print sai do seu computador.
- **Atalho à sua escolha.** O Printsy recebe o Print Screen antes do Windows, sem desligar nada.

## Instalar

| Arquivo | Para quem |
|---|---|
| **Printsy-1.0.0-Instalador.exe** | Quer instalar e usar. Não pede senha de administrador |
| **Printsy-1.0.0-portatil.zip** | Prefere só extrair e abrir `Printsy.exe` |

[Baixe na página de lançamentos](https://github.com/TutsGita/Printsy/releases/latest). Funciona no Windows 10 (versão 1809 ou mais nova) e 11, de 64 bits. O programa é em português.

> [!NOTE]
> O Printsy ainda não tem assinatura digital, um certificado que identifica o autor. Por isso o Windows pode mostrar "O Windows protegeu o computador". Se você baixou desta página, clique em **Mais informações** e em **Executar assim mesmo**.

<details>
<summary>Conferir se o arquivo saiu mesmo deste código</summary>

O GitHub monta os arquivos e registra a origem de cada um. Com o [GitHub CLI](https://cli.github.com), confira:

```powershell
gh attestation verify Printsy-1.0.0-Instalador.exe --repo TutsGita/Printsy
```

</details>

## Atalhos mais usados

| Tecla | Faz |
|---|---|
| Print Screen | Capturar |
| T, A, S | Texto, seta, nota |
| M, N, X | Marca-texto, número, tarja |
| I, E | Pegar cor, copiar o texto da imagem |
| O | Enviar ao Obsidian |
| Enter | Copiar |
| Ctrl+S | Salvar |

O [guia completo](docs/guia.md) tem todas as teclas e detalhes.

## Compilar

Em Windows, com PowerShell:

```powershell
.\preparar.ps1
.\build.ps1
```

O primeiro baixa o compilador [Zig](https://ziglang.org); o segundo gera os programas em `pronto`. Para testar, `.\build.ps1 -Teste` e depois `.\testes\saida\teste.exe`.

## Licença

[MIT](LICENSE): use, modifique e distribua, mantendo o aviso de autoria. As bibliotecas embutidas estão em [LICENCAS-DE-TERCEIROS.txt](LICENCAS-DE-TERCEIROS.txt).

Inspirado no Lightshot e no Flameshot, com código próprio. Sem ligação com esses projetos nem com o Obsidian.
