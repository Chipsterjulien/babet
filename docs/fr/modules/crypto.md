> [English](../../en/modules/crypto.md) | **Français**

# Chiffrement authentifié avec babet.crypto

Le module fournit de l’aléa, la dérivation de clés et le chiffrement en mémoire ou sur fichier, dans le CLI, les exécutables générés et les workers. Il utilise le fournisseur OpenSSL du runtime. Une opération réussie renvoie la valeur et `nil`. Un échec renvoie `nil, err`. Une erreur de type, de nombre d’arguments, de borne d’option ou une option inconnue lève une erreur Lua. Les chaînes sont binaires, octets NUL compris.

## Dériver et utiliser des clés

```lua
local c = babet.crypto
local salt = assert(c.randomBytes(16)) -- conserver ce sel pour la réouverture
local master = assert(c.argon2id(password, salt))
local key = assert(c.hkdf(master, "", "notes.content.v1", 32))
local blob = assert(c.encrypt(key, "Bonjour", {aad = "note:42"}))
local text, err = c.decrypt(key, blob, {aad = "note:42"})
```

| Appel | Contrat |
| --- | --- |
| `randomBytes(n)` | 1 à 1 048 576 octets de la source aléatoire d’OpenSSL. |
| `argon2id(password, salt, opts?)` | Argon2id v1.3. Mot de passe de 0 à 65 536 octets et sel de 8 à 1 024 octets. |
| `hkdf(key, salt, info, length)` | HKDF-SHA256, extraction puis expansion. Clé de 1 à 1 024 octets, sel et contexte de 0 à 1 024 octets, résultat de 1 à 8 160 octets. Le sel vide utilise le défaut de la RFC 5869. |
| `encrypt(key, plaintext, opts?)` / `decrypt(key, blob, opts?)` | AES-256-GCM, clé de 32 octets et clair limité à 256 Mio. L’option `aad` est une chaîne, vide par défaut. Elle est authentifiée et doit être reproduite à l’identique lors de la lecture. |

| Option Argon2id | Défaut | Entiers acceptés |
| --- | --- | --- |
| `memory` (Kio) | 65536 | De 8 × `parallelism` à 4194304 |
| `iterations` | 3 | 1 à 100 |
| `parallelism` (voies) | 4 | 1 à 16 |
| `length` (octets) | 32 | 16 à 64 |

Le calcul utilise un thread OpenSSL. La dérivation et les opérations sur fichiers bloquent le thread appelant. Un worker peut effectuer tout le traitement sur place. Le transport des workers exige des chaînes UTF-8 sans NUL. Si une clé doit traverser cette frontière, il faut l’encoder puis la décoder, par exemple en Base64. Cet encodage crée une copie du secret. Les tampons natifs de Babet contenant les clés ou le clair sont effacés à leur libération. Les chaînes Lua restent sous le contrôle du ramasse-miettes. Lua peut conserver d’autres copies jusqu’à leur collecte.

Le chiffrement protège les données au repos. Un programme malveillant lancé sous le même compte utilisateur peut, selon ses accès à la session, intercepter la saisie ou récupérer des données après le déverrouillage. `babet.setDumpable(false)` limite les dumps et certains accès du débogueur. L’isolation d’un programme hostile requiert une frontière distincte, par exemple un autre compte.

## Fichiers

| Appel | Résultat |
| --- | --- |
| `encryptFile(key, src, dst, opts?)` | Chiffre un fichier régulier par morceaux et publie le résultat dans `dst`. |
| `decryptFile(key, src, dst, opts?)` | Publie le clair après authentification de tous les morceaux. |
| `encryptToFile(key, data, dst, opts?)` | Chiffre une chaîne déjà en mémoire vers un fichier. |
| `decryptFromFile(key, src, opts?)` | Renvoie le clair en mémoire. `max_size` vaut 64 Mio par défaut, de 0 octet à 1 Gio. La taille est contrôlée avant le déchiffrement. Après authentification complète, Lua reçoit le tampon du résultat sans seconde copie intégrale. Un manque de mémoire renvoie `nil, err`. |
| `isEncryptedFile(path)` | Renvoie un booléen selon la présence de la signature de huit octets. L’authenticité se vérifie au déchiffrement. Une erreur de lecture renvoie `nil, err`. |

Les trois fonctions d’écriture renvoient `true, nil`. Elles acceptent `aad`, `overwrite` (défaut `false`), `permissions` (défaut 0600, entier de 0 à 511) et `durable` (défaut `true`). Les deux options de lecture de `decryptFromFile` sont `aad` et `max_size`. Un lien source vers un fichier régulier est suivi. Une destination qui désigne le même inode est refusée.

La publication reprend le contrat de [writeFileAtomic](write-file-atomic.md). Le temporaire privé est créé dans le dossier cible. Une erreur de lecture ou d’authentification le supprime et préserve toute destination antérieure. Si seule la synchronisation finale du dossier échoue après publication, le nouveau fichier est déjà visible et sa durabilité reste incertaine. Le déchiffrement vers un fichier utilise le disque de destination pour son temporaire. Un arrêt brutal du processus ou de la machine peut laisser ce temporaire sur disque. Pour une image à afficher sans fichier clair, passer le résultat de `decryptFromFile` à `gui.picture {data = ...}`.

## Formats v1

**Chaîne.** Deux octets `01 01` (version, AES-256-GCM), un nonce aléatoire de 12 octets, le chiffré, puis l’étiquette de 16 octets. L’AAD est la concaténation de `01 01` et de l’AAD de l’appelant. Un blob vide de contenu occupe 30 octets.

**Fichier.** Les 44 octets d’en-tête contiennent `BABETENC` (8 octets), la version 1, l’algorithme 1, le logarithme en base 2 de la taille de morceau, l’octet réservé 0 et le sel aléatoire de 32 octets. La clé de fichier est `HKDF-SHA256(key, sel, "babet.crypto.stream.v1", 32)`. L’écriture utilise des morceaux de 65 536 octets. La lecture accepte des exposants de 12 à 24.

Chaque morceau porte une étiquette GCM de 16 octets. Son nonce contient quatre octets nuls et son index sur huit octets non signés en ordre réseau, à partir de zéro. Son AAD concatène l’en-tête, l’index sur huit octets, un octet final (1 pour le dernier, 0 sinon), puis l’AAD de l’appelant. La fin du fichier détermine le dernier morceau, qui peut être plein. Un fichier vide contient un seul morceau final vide.

| Erreur stable | Signification |
| --- | --- |
| `invalid format` | Format trop court, signature absente, exposant invalide ou octet réservé non nul. |
| `unsupported version` | Version ou algorithme inconnu. |
| `authentication failed` | Clé ou AAD incorrecte, contenu altéré ou longueur des enregistrements incohérente. |
| `too large` | Limite de taille dépassée. |

Les erreurs de fichiers contiennent le diagnostic système. Pour le chiffrement des pages SQLite et des sauvegardes, voir le [module SQLite](sqlite.md).
