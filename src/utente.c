/*
Processi di tipo utente. In base alla situazione delle code alle varie stazioni di erogazione cibo, l’utente
decide in quale coda inserirsi; ottenuto il piatto, decide se procedere alla cassa o passare a un’altra stazione di
distribuzione cibo, e poi recarsi alla cassa. Una volta pagati alla cassa i piatti ottenuti, mangia per un tempo
proporzionale al numero di piatti acquistati, e poi torna a casa/ufficio/aula.
– Prima di iniziare a consumare i pasti, gli utenti devono passare a pagare presso la stazione cassa.

Esistono NOF USERS processi di tipo utente. Il processo utente decide se recarsi in mensa e sceglie cosa
mangiare

I processi di tipo utente si recano presso la mensa. Pi`u in dettaglio, ogni giorno ogni processo utente:
• Stabilisce il menu che vuole acquistare (secondo un criterio stabilito dal progettista); ad esempio legge il
file di configurazione menu.txt in cui sono elencate diverse alternative, e contiene almeno due primi e due
secondi, oltre a dolce e caff`e. Il file di configurazione deve rispettare una sintassi definita dal progettista, e la
composizione del menu potr`a essere modificata in sede di esame;
• In base alla composizione del menu scelto –che deve includere almeno un primo, un secondo ed eventualmente
il dolce-caff`e– si reca alle stazioni che forniscono i prodotti desiderati;
• Attende il proprio turno e l’erogazione del piatto presso ciascuna stazione di distribuzione;
• Al momento in cui l’utente sta per essere servito pu`o capitare che il piatto desiderato sia terminato: in questo
caso l’utente sceglier`a un altro piatto dello stesso tipo (primi o secondi). Se tutti i piatti di quel tipo sono
terminati, manger`a solo secondo o solo primo. Se tutti i piatti di entrambi i tipi sono terminati, desiste ed
esce;
• Dopo avere ottenuto i piatti scelti, passa in cassa e paga;
• Si siede in una stazione di refezione dove consuma il pasto acquistato. All’interno della mensa esiste un
numero di posti complessivo NOF TABLE SEATS: per potersi sedere a un tavolo, l’utente deve verificare che ci
sia almeno un posto libero; altrimenti attende che si liberi un posto.
Se al termine della giornata l’utente si trova ancora in coda, abbandona la mensa rinunciando al pasto. Il numero
di utenti che rinunciano `e uno dei parametri da monitorare.

*/