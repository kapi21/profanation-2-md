/* Driver MSU-MD de Krikzz (https://github.com/krikzz/msu-md, licencia MIT): msu_drv() devuelve en D0 0 si hay Mega CD / MSU-MD y 1 si no.
   Es independiente de la posicion (copia su codigo de subCPU con acceso relativo al PC), asi que puede ir en cualquier sitio de la ROM. */
    .section .text
    .align 2
    .global msu_drv
msu_drv:
    .incbin "msu/msu-drv.bin"
    .align 2
