/*
Esistono risorse di tipo stazione di distribuzione cibo e stazioni di refezione (o, meno pomposa-
mente, tavoli); ogni stazione `e destinata a fornire un solo tipo di cibo (primo/secondo-contorno/dolce-caff`e),
oppure a consentire agli utenti di consumare il cibo acquistato. Esiste inoltre un altro tipo di stazione, la
stazione cassa.
• Ogni stazione di distribuzione `e dotata di un certo numero di postazioni: NOF WK SEATS PRIMI, NOF WK SEATS SE-
CONDI, NOF WK SEATS COFFEE, NOF WK SEATS CASSA.

All’inizio della giornata, gli operatori sono associati a una stazione (di tipo distribuzione o cassa) dal responsabi-
le mensa che assegna sempre almeno un operatore a ciascuna stazione, e poi utilizza come criterio preferenziale
quello di assegnare pi`u operatori a mansioni il cui tempo medio di svolgimento (AVG SRVC ∗) `e pi`u alto. La politica
di associazione operatore-servizio `e definita dal progettista, e deve essere applicata all’inizio di ogni giornata.
Le stazioni di refezione dei primi e dei secondi vengono inizializzate –all’inizio di ogni giorno– con un numero
pari a AVG REFILL PRIMI e AVG REFILL SECONDI di porzioni per ciascun tipo di piatto; e poi alimentate, ogni 10
minuti, fino ad un massimo numero di porzioni MAX PORZIONI PRIMI e MAX PORZIONI SECONDI, uguale per tutti i
tipi di piatti.
La stazione dolce e caff`e ha invece una quantit`a illimitata di porzioni

*/