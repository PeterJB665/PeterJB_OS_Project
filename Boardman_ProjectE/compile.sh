set -e
rm -f diskc.img kernel *.o
nasm -f bin bootload.asm -o bootload
gcc loadFile.c -o loadFile

dd if=/dev/zero of=diskc.img bs=512 count=2880
dd if=bootload of=diskc.img bs=512 count=1 conv=notrunc
dd if=/dev/zero of=diskc.img bs=512 seek=1 count=2 conv=notrunc

bcc -ansi -c -o kernel_c.o kernel.c
as86 kernel.asm -o kernel_asm.o
ld86 -o kernel -d kernel_asm.o kernel_c.o
dd if=kernel of=diskc.img bs=512 seek=3 conv=notrunc

bcc -ansi -c -o shell_c.o shell.c
as86 userlib.asm -o userlib_asm.o
ld86 -o shell -d shell_c.o userlib_asm.o

bcc -ansi -c -o number_c.o number.c
as86 userlib.asm -o userlib_asm.o
ld86 -o number -d number_c.o userlib_asm.o

bcc -ansi -c -o letter_c.o letter.c
as86 userlib.asm -o userlib_asm.o
ld86 -o letter -d letter_c.o userlib_asm.o

#./loadFile kernel.c
./loadFile shell
./loadFile message.txt
./loadFile tstpr1
./loadFile tstpr2
./loadFile number
./loadFile letter
