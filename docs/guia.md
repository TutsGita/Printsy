# Guia do Printsy

1. Abra o Printsy. Um aviso no canto confirma que ele está ativo, e o ícone fica perto do relógio. Na versão portátil, `Printsy.exe` e `PrintsyEditor.exe` precisam ficar na mesma pasta.
2. Aperte Print Screen e arraste a área. Um clique sem arrastar pega a tela inteira.

O Printsy recebe o Print Screen antes da captura do Windows e do Lightshot. Nada precisa ser desligado. Para isso o Windows avisa o programa a cada tecla apertada; ele só confere se é o Print Screen e não guarda nada. Com outro atalho escolhido, esse aviso fica desligado.

Botão direito no ícone: capturar, **Mudar atalho**, abrir a pasta dos prints, iniciar com o Windows e sair.

| Tecla | Faz |
|---|---|
| V | Mover: arraste qualquer anotação. Arraste no vazio para selecionar várias |
| Shift+clique, Ctrl+A | Com Mover: somar à seleção; selecionar tudo |
| Alt+arrastar | Duplicar a anotação ou as selecionadas |
| Ctrl+arrastar no vazio | Com Mover: mover a área |
| Delete | Apagar a anotação escolhida (a que você acabou de fazer já vem escolhida) |
| Shift ao desenhar | Linha e seta retas ou a 45 graus; caixa quadrada e círculo redondo |
| T, A, L, R, P, M | Texto, seta, linha, caixa, caneta, marca-texto |
| C | Círculo |
| S | Nota adesiva: clique e escreva |
| N | Numerar passos: cada clique põe o próximo número |
| X, B | Esconder com tarja ou com blur |
| E | Copiar o texto que está na imagem |
| F | Fixar o print na tela |
| O | Caderno: enviar ao Obsidian com assunto, legenda e cores |
| I | Conta-gotas: o clique copia o código da cor; Shift+clique também usa no desenho |
| G | Moldura |
| W | Espaço em branco em volta do print, para anotar ao lado. Aperte de novo para tirar |
| Roda do mouse | Tamanho do texto ou do traço |
| Ctrl+Z, Ctrl+Y | Desfazer, refazer |
| Enter ou Ctrl+C, Ctrl+S, Ctrl+D | Copiar, salvar na pasta padrão, salvar em outra pasta |
| Setas, Shift+setas | Mover e redimensionar a área; com uma anotação escolhida, movem a anotação |
| Esc | Termina o texto; depois, fecha. Com anotações feitas, pede um segundo Esc |

- **Duas opções no mesmo botão:** Texto, Seta, Caixa e Esconder têm um canto marcado. Clique de novo para trocar (texto com ou sem fundo; seta e linha; caixa e círculo; tarja e blur).
- **Corrigir o que acabou de desenhar:** arraste para mover (caixa, círculo, tarja e blur pela borda), puxe as bolinhas para esticar, Delete apaga. Não precisa trocar de ferramenta. Traços de caneta e marca-texto só movem com Mover.
- **Seta que gruda:** comece ou termine a seta na borda de uma caixa ou círculo, ou em cima de um texto ou nota. Ela acompanha quando você move. Para soltar, mova só a seta.
- **Espaço em branco:** puxe a borda da área para aumentar o branco. Se não couber na tela, o print é reduzido e perde nitidez.
- **Caderno no Obsidian:** aperte O, escreva a legenda e Enter.
  - O assunto vira o nome da nota e fica lembrado para o próximo print. Tab troca de campo; a setinha, ou a tecla para baixo, mostra os assuntos que já existem.
  - A nota fica em `Prints`, dentro do cofre, com uma linha de tabela para cada print. As imagens ficam em `Prints/Imagens`. Sem assunto, vai para a nota `Prints`.
  - "Pegar cor", ou Ctrl+I, junta até 4 cores ao print. Clique numa cor para tirar.
  - Se você escrever embaixo da tabela, o próximo print começa outra tabela depois do seu texto. O Printsy só acrescenta no fim da nota, nunca apaga.
- **Só copiar uma cor:** Print Screen, I e clique, sem escolher a área. O conta-gotas também fica no painel de cor; por ali, a cor vai direto para o desenho.
- **Outra pasta:** setinha ao lado de Salvar.
- **Barra na frente da imagem:** arraste pelos pontinhos à esquerda.
- **Texto pronto:** arraste para mover, clique para corrigir (com Mover, dois cliques). Texto comprido quebra a linha sozinho na borda da área.
- **Depois de salvar:** um aviso no canto mostra onde ficou; clique nele para abrir a pasta.
- **Cor, tamanho e fundo do texto** ficam guardados para a próxima captura.
- **Print fixado:** arraste para mover, roda do mouse muda o tamanho, botão direito abre as opções, Esc ou dois cliques fecham.
- **Senha ou documento:** use a tarja. O blur tem sempre a mesma força, mas às vezes pode ser revertido.

As configurações ficam em `printsy.ini`, ao lado do programa. Desinstalar apaga esse arquivo; os prints ficam. Nada é enviado para a internet: a leitura de texto é do próprio Windows, e o Obsidian recebe a imagem e a nota direto na pasta do cofre.
