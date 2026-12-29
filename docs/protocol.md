# Protokół radia internetowego

Klient i serwer wymieniają wiadomości przez jedno połączenie TCP.

## Ramka

Każda wiadomość to jedna ramka: nagłówek (5 bajtów) i dane.

| Przesunięcie | Rozmiar         | Pole    | Znaczenie                                                                            |
| ------------ | --------------- | ------- | ------------------------------------------------------------------------------------ |
| 0            | 1 bajt          | Typ     | Rodzaj wiadomości.                                                                   |
| 1            | 4 bajty         | Długość | Liczba bajtów danych, co najmniej 1. Bez znaku, w kolejności sieciowej.              |
| 5            | Według długości | Dane    | Obiekt JSON w UTF-8 bez zbędnych białych znaków albo surowe bajty, zależnie od typu. |

- Nieznany typ, zły kierunek, błędna długość, niepoprawny JSON lub brak poprawnego `requestId` kończą połączenie.
- Inne błędne pola przy poprawnym `requestId` dają odpowiedź `BAD_REQUEST`.
- Dane wiadomości od klienta mają najwyżej 64 KiB. Większą długość serwer odrzuca od razu po odebraniu nagłówka.

## Pola

`uint64` zapisujemy w JSON jako tekst z liczbą dziesiętną, np. `"7"`.

| Pole           | Format                       | Znaczenie                                                                                  |
| -------------- | ---------------------------- | ------------------------------------------------------------------------------------------ |
| `requestId`    | Liczba od 1 do 2 147 483 647 | Nadaje klient, serwer odsyła w `RESULT`. Unikatowy wśród niezakończonych żądań połączenia. |
| `trackId`      | `uint64`                     | Nadaje serwer przy dodaniu do kolejki. Nie powtarza się do ponownego uruchomienia serwera. |
| `name`         | Tekst do 255 bajtów UTF-8    | Nazwa pliku bez ścieżki i znaków sterujących.                                              |
| `track`        | `trackId`, `name`            | Jedno nagranie.                                                                            |
| `queue`        | Tablica `track`              | Oczekujące nagrania w kolejności odtwarzania.                                              |
| `currentTrack` | `track` lub `null`           | Bieżące nagranie, `null` oznacza oczekiwanie.                                              |
| `queueVersion` | `uint64`                     | Wersja kolejki. Zaczyna się od `"0"` i rośnie o 1 po każdej zmianie.                       |
| `baseVersion`  | `uint64`                     | Wersja kolejki, którą widział klient, zlecając zmianę kolejności.                          |
| `trackIds`     | Tablica `trackId`            | Nowa kolejność nagrań.                                                                     |
| `sizeBytes`    | `uint64` większe od 0        | Rozmiar całego pliku.                                                                      |

## Serwer -> klient

| Typ    | Komunikat       | Dane                                          | Znaczenie                                                           |
| ------ | --------------- | --------------------------------------------- | ------------------------------------------------------------------- |
| `0x01` | `STATE`         | `queueVersion`, `queue`, `currentTrack`       | Pełny stan. Zawsze pierwsza wiadomość po połączeniu i tylko wtedy.  |
| `0x02` | `QUEUE_CHANGED` | `queueVersion`, `change`, pola z tabeli niżej | Zmiana kolejki i jej nowa wersja.                                   |
| `0x03` | `TRACK_STARTED` | `track`                                       | Początek nagrania.                                                  |
| `0x04` | `TRACK_ENDED`   | `trackId`, `reason`                           | Koniec nagrania: `finished` (naturalny) lub `skipped` (pominięcie). |
| `0x05` | `AUDIO`         | Surowe bajty                                  | Jedna pełna ramka MP3 bieżącego nagrania.                           |
| `0x06` | `RESULT`        | `requestId`, `code`, pola zależne od kodu     | Odpowiedź na żądanie.                                               |

| `change`    | Pole       | Znaczenie                                                 |
| ----------- | ---------- | --------------------------------------------------------- |
| `appended`  | `track`    | Dodano na końcu.                                          |
| `removed`   | `trackId`  | Usunięto na żądanie lub z powodu rozpoczęcia odtwarzania. |
| `reordered` | `trackIds` | Ustawiono nową kolejność.                                 |
| `cleared`   | Brak       | Opróżniono kolejkę.                                       |

## Klient -> serwer

| Typ    | Komunikat       | Dane                                   | Znaczenie                                                           |
| ------ | --------------- | -------------------------------------- | ------------------------------------------------------------------- |
| `0x10` | `REORDER_QUEUE` | `requestId`, `baseVersion`, `trackIds` | Ustawia kolejność. Zawiera każde oczekujące nagranie dokładnie raz. |
| `0x11` | `REMOVE_TRACK`  | `requestId`, `trackId`                 | Usuwa oczekujące nagranie.                                          |
| `0x12` | `CLEAR_QUEUE`   | `requestId`                            | Usuwa wszystko, co oczekuje w chwili przyjęcia żądania.             |
| `0x13` | `SKIP_TRACK`    | `requestId`, `trackId`                 | Pomija nagranie, które słyszy użytkownik, jeśli nadal jest bieżące. |
| `0x14` | `UPLOAD_BEGIN`  | `requestId`, `name`, `sizeBytes`       | Rozpoczyna przesyłanie pliku.                                       |
| `0x15` | `UPLOAD_CHUNK`  | Surowe bajty, do 16 384                | Kolejny fragment pliku.                                             |
| `0x16` | `UPLOAD_FINISH` | `requestId` z `UPLOAD_BEGIN`           | Kończy przesyłanie.                                                 |
| `0x17` | `UPLOAD_CANCEL` | `requestId` z `UPLOAD_BEGIN`           | Anuluje przesyłanie, tylko przed `UPLOAD_FINISH`.                   |

## Kody odpowiedzi

Każde żądanie dostaje jedną odpowiedź końcową. `UPLOAD_READY` jest odpowiedzią pośrednią, a wynik całego przesyłania dotyczy `requestId` z `UPLOAD_BEGIN`.

| `code`               | Znaczenie                                                                                                            |
| -------------------- | -------------------------------------------------------------------------------------------------------------------- |
| `OK`                 | Wykonano. Po przyjęciu pliku zawiera też `trackId`.                                                                  |
| `NO_CHANGE`          | Nic się nie zmieniło: spóźnione pominięcie, ta sama kolejność lub pusta kolejka.                                     |
| `CONFLICT`           | Odrzucono. Pole `reason`: `stale_version` (stara wersja kolejki) lub `track_not_queued` (nagrania nie ma w kolejce). |
| `BAD_REQUEST`        | Błędne pola, np. powtórzone ID.                                                                                      |
| `UPLOAD_READY`       | Można wysyłać fragmenty.                                                                                             |
| `UPLOAD_IN_PROGRESS` | Ten klient już przesyła plik.                                                                                        |
| `UPLOAD_CANCELLED`   | Przesyłanie anulowano.                                                                                               |
| `QUEUE_FULL`         | Kolejka osiągnęła limit.                                                                                             |
| `FILE_TOO_LARGE`     | Deklarowany rozmiar przekracza limit serwera.                                                                        |
| `SIZE_MISMATCH`      | Odebrano więcej lub mniej bajtów, niż zadeklarowano.                                                                 |
| `INVALID_MP3`        | Plik uszkodzony lub nieobsługiwany.                                                                                  |
| `STORAGE_ERROR`      | Serwer nie mógł zapisać pliku.                                                                                       |

## Kolejność wiadomości

- Serwer rozpatruje żądania w kolejności odebrania. Zmiany kolejki i nagrania wysyła do wszystkich klientów, przed `RESULT` żądania, które je wywołało.
- W `REORDER_QUEUE` serwer najpierw sprawdza `baseVersion`: starsza daje `CONFLICT` bez sprawdzania `trackIds`. Nowsza oraz powtórzone, brakujące lub obce ID dają `BAD_REQUEST`.
- Przejście do następnego nagrania: `TRACK_ENDED`, `QUEUE_CHANGED` (`removed`), `TRACK_STARTED`, `AUDIO`. Jeśli nic nie grało lub kolejka jest pusta, odpowiednie wiadomości są pomijane.
- Klient odtwarza z opóźnieniem, więc wyświetla nazwę nagrania aktualnie słyszanego, a nie ostatniego `TRACK_STARTED`. To samo nagranie wskazuje w `SKIP_TRACK`.
- Serwer może pominąć niewysłane jeszcze `AUDIO`, ale nie zmienia kolejności pozostałych wiadomości.
- Po `skipped` klient czyści bufor audio, po `finished` odtwarza go do końca.

## Przesyłanie pliku

1. Klient wysyła `UPLOAD_BEGIN` i czeka na `UPLOAD_READY` lub odmowę. Jedno połączenie przesyła naraz jeden plik.
2. Klient wysyła kolejne `UPLOAD_CHUNK`. Między nimi może wysyłać inne żądania, cały czas odbiera audio.
3. Klient wysyła `UPLOAD_FINISH`. Serwer sprawdza rozmiar, format i miejsce w kolejce, a potem dodaje plik na jej koniec.

`QUEUE_FULL` może przyjść już po `UPLOAD_BEGIN`, żeby klient nie wysyłał pliku na darmo. Po `UPLOAD_FINISH` serwer sprawdza limit ponownie.

W trakcie przesyłania odpowiedź `BAD_REQUEST` dostaje (nie przerywając przesyłania):

- inne żądanie z `requestId` trwającego przesyłania,

- `UPLOAD_FINISH` lub `UPLOAD_CANCEL` z innym `requestId` niż trwające przesyłanie.

Po błędzie, anulowaniu lub rozłączeniu serwer usuwa niekompletny plik. Fragmenty pliku, `UPLOAD_FINISH` i `UPLOAD_CANCEL` bez trwającego przesyłania ignoruje, bo mogły zostać wysłane przed odebraniem błędu. Kolejne `UPLOAD_BEGIN` klient wysyła dopiero po odpowiedzi końcowej i po zakończeniu wysyłania starych fragmentów.
