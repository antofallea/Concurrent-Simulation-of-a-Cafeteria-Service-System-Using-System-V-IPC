/*
Gestisce la simulazione, e mantiene le statistiche su richieste e servizi erogati
dalla mensa. Genera tutti gli altri processi del simulatore.
Il processo responsabile mensa `e responsabile dell’avvio della simulazione, della creazione delle risorse di tipo
stazione distribuzione e stazione refezione, dei processi operatore e utente, delle statistiche e della termi-
nazione. Si noti bene che il processo responsabile mensa non si occupa dell’aggiornamento delle statistiche, ma
solo della loro lettura, secondo quanto indicato. All’avvio, il processo responsabile mensa:
• crea NOF WORKERS processi di tipo operatore e operatore cassa, assegnandoli alle stazioni di distribuzione
o alle casse, garantendo che nessuna stazione rimanga senza operatore.
• crea NOF USERS processi di tipo utente.
• crea le 4 stazioni distribuzione per primi, secondi, caff`e e la cassa.
• crea NOF WK SEATS PRIMI, NOF WK SEATS SECONDI, NOF WK SEATS COFFEE, NOF WK SEATS CASSA risorse di tipo
postazione, per la corrispondente stazione di distribuzione.
• crea NOF TABLE SEATS risorse di tipo stazione refezione.
Successivamente il responsabile mensa avvia la simulazione, che avr`a come durata SIM DURATION giorni, dove
ciascun minuto `e simulato dal trascorrere di N NANO SECS nanosecondi.
La simulazione deve cominciare solamente quando tutti i processi cassiere, operatore e utente sono stati creati
e hanno terminato la fase di inizializzazione.
Alla fine di ogni giornata, il processo responsabile mensa dovr`a stampare le statistiche totali e quelle della
giornata, che comprendono:
    • il numero di utenti serviti totali nella simulazione;
    • il numero di utenti non serviti totali nella simulazione;
    • il numero di utenti serviti in media al giorno;
    • il numero di utenti non serviti in media al giorno;
    • il numero di piatti distribuiti totali e per tipo (primo, secondo-contorno, dolce-caff`e) nella simulazione;
    • il numero di piatti avanzati totali e per tipo (primo, secondo-contorno, dolce-caff`e) nella simulazione;
    • il numero di piatti distribuiti in media (totali e per tipo) al giorno;
    • il numero di piatti avanzati in media (totali e per tipo) al giorno;
    • il tempo medio (complessivo e su ciascuna stazione) di attesa degli utenti nella simulazione;
    • il tempo medio di attesa (complessivo e su ciascuna stazione) degli utenti nella giornata;
    • il numero di operatori attivi durante la giornata. Un operatore si considera attivo se `e riuscito ad accedere
    ad una postazione;
    • il numero di operatori attivi durante la simulazione;
    • il numero medio di pause effettuate nella giornata e il totale di pause effettuate durante la simulazione;
    • il ricavo giornaliero;
    • il ricavo totale su tutta la simulazione e medio per ciascuna giornata (a fine simulazione).

La simulazione termina in una delle seguenti circorstanze:
timeout raggiungimento della durata impostata a SIM DURATION giorni;
overload numero di utenti in attesa al termine della giornata maggiore del valore OVERLOAD THRESHOLD.
Il gruppo di studenti deve produrre e consegnare, nell’archivio contenente il progetto, diverse configurazioni (file
config timeout.conf e config overload.conf) in grado di generare la terminazione nei casi sopra descritti.
Al termine della simulazione, l’output del programma deve riportare anche la causa di terminazione e le
statistiche finali.
*/ 