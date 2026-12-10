# Como compilar sem instalar nada (GitHub) e gravar pelo navegador

1. O repositorio ja esta pronto: o workflow fica em `.github/workflows/build.yml` (na raiz do repositorio) e compila a pasta `firmware/` a cada push.
2. Aba Actions > "Compilar firmware" > acompanhe. Se falhar, copie o erro e me mande.
3. Ao terminar, baixe o artefato `s30dash-completo` (zip com s30dash-completo.bin).
4. Chrome (cabo USB de DADOS) > espressif.github.io/esptool-js > Connect > escolha a porta > endereco 0x0 > arquivo s30dash-completo.bin > Program.

Controles (etapa 1, dados simulados):
- Girar o dial: troca de tela. Clique: acao da tela (Viagem zera, Manutencao troca o item, Codigos apaga). Segurar o clique na Manutencao: marcar como feito.
- K0 (clique): horizontal <-> vertical. K0 (segurar 0,7 s): abre/fecha Oficina (codigos).
- A temperatura simulada sobe sozinha a cada 150 s: aviso amarelo a 105 C, alerta vermelho a 110 C (clique silencia).
