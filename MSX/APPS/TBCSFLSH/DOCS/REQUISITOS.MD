# TBC Spider Flasher

## Descrição do software

O TBC Spider Flasher é um software que permite gravar arquivos ROM na Spider Flash

<https://github.com/konkotgit/MSX-Spider-Flash-Cart>

A ideia é usar a interface visual do TBCommander

<https://github.com/tbytecreator/MSX-Assembly/tree/main/MSX/APPS/TBC>

para exibir todos os arquivos .ROM (roms de MSX) em um disco e ao pressionar enter sobre um desses arquivos, usar a ferramenta wrtsst.com para fazer o flash da rom na Spider Flash.

A documentação do WRTSST.COM está disponível em :
<https://github.com/hra1129/MSX_MegaSCC_for_SST39SF040/tree/main/tools/wrtsst>

## Tarefas para o desenvolvimento

1. Leia o projeto <https://github.com/tbytecreator/MSX-Assembly/tree/main/MSX/APPS/TBC> e crie uma cópia desse software com apenas as opções 1, "Flash" e 10 "EXIT". O aplicativo deve apresentar em sua interface apenas os arquivos com a extensão .ROM do disco selecionado, e deve ter apenas uma janela.

2. Na pasta DOS, adicione uma pasta chamada "A", e nessa pasta adicione o MSX-DOS, o WRTSST.COM e o resultado da compilação dos arquivos fonte desse projeto (que estarão na pasta SRC) que deve ter o nome TBCSFLSH.COM

3. Crie um arquivo make.sh que deve compilar os fontes usando o compilador PASMO, colocar o arquivo executável na pasta DOS/A/, e que execute o OpenMSX com a máquina Gradiente GPC-1 (siga o exemplo do TBCommander). A pasta DOS/A/ deve ter um arquivo autoexec.bat que execute o TBCSFLSH.COM após o boot.

4. Na pasta SRC coloque os fontes do aplicativo em Assembly do Z80. O Aplicativo deve exibir uma tela com todos os arquivos .ROM no disco selecionado, e ao ser pressionado enter ou a tecla 1, ou a tecla F1, o programa deve chamar o app WRTSST.COM com o nome do arquivo selecionado como parâmetro. Leia a documentação <https://github.com/hra1129/MSX_MegaSCC_for_SST39SF040/tree/main/tools/wrtsst> e monte o comando que deve ser enviado ao MSX-DOS para o flash da rom. O Aplicativo deve monitorar se o arquivo teve seu flash executado com sucesso, e voltar para a interface do programa após o flash.

5. Após a implementação do programa, adicione na pasta DOCS um manual de uso do aplicativo, com o nome MANUAL.MD
