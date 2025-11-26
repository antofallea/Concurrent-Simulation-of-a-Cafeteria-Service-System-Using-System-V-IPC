/*
Processo operatore (che puo essere operatore_stazione_primi.c o operatore_stazione_secondi.c o operatore_stazione_coffe.c o operatore_cassa.c o NOF WORKERS processi di tipo operatore: hanno un orario di lavoro, ed effettuano pause casuali)
All’inizio di ogni giornata lavorativa, l’operatore:
• compete con gli altri operatori per il posto presso la stazione a cui il responsabile mensa l’ha assegnato;
• se ne trova uno, comincia il proprio turno che terminer`a alla fine della giornata lavorativa;
• con un massimo di NOF PAUSE volte durante ciascuna giornata, l’operatore pu`o decidere (secondo un criterio
scelto dal programmatore) di interrompere il servizio per poi riprendere il proprio compito dopo la pausa.
Non tutti gli operatori possono andare in pausa contemporaneamente: non `e consentito agli operatori lasciare
la stazione non presidiata (almeno un operatore deve sempre essere attivo). In caso un operatore decida di
mettersi in pausa:
– termina di servire il cliente che stava servendo;
– lascia libera la stazione occupata;
– aggiorna le statistiche.
Il processo operatore che al suo arrivo non trova una postazione libera resta in attesa che una postazione si liberi
(per una pausa di un altro operatore)
*/