#pragma once
/* Liaison UART StamPLC <-> CM5. */
#define TRANSPORT_UART_NUM        1           /* UART_NUM_1 */
#define TRANSPORT_BAUDS           921600
/* ATTENTION [A CONFIRMER SUR LE CABLAGE] : G9 = GPIO.EXT broche 11, G11 = GPIO.EXT broche 14 (Specification StamPLC v3.3). Lequel est TX
 * et lequel est RX n'est pas fixe : TX du StamPLC doit aller au RX du CM5. Si les fils sont inverses, echanger ces deux lignes. */
#define TRANSPORT_PIN_TX          9
#define TRANSPORT_PIN_RX          11
#define TRANSPORT_RX_TAMPON       2048
#define TRANSPORT_TX_TAMPON       1024
#define TRANSPORT_RX_TACHE_PILE   4096
#define TRANSPORT_RX_TACHE_PRIO   10
