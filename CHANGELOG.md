# Changelog

This file attempts to document the recent release history of Mulberry.

The format is based on [Common Changelog](https://common-changelog.org/).

For the commercial-era changelog (versions up to 4.0.8), see `Build/Bits/`.
For granular change history, see `git log`.

## [4.2a1] - 2026-04-25

First version with significant development activity in over a decade.
This version brings Mulberry to modern 64-bit Linux with current
compilers and libraries, fixes numerous long-standing bugs, and
recovers work from the original developer's SVN repository.

Development and testing focused exclusively on Linux (x86_64,
Ubuntu 24.04, GCC 13). Some incidental fixes for Win32 and macOS
are included (mostly from recovered SVN patches and code analysis)
but are entirely untested. Building for other platforms may or may
not work.

### Recovered patches from original developer

Sixteen patches by Cyrus Daboo were recovered from his Subversion
repository (archived by the Wayback Machine before it went offline) and
integrated into the codebase. These fixes were never included in any
public build or fork. Each patch was individually reviewed and adapted
where necessary.

Notable recovered fixes include: drag-and-drop data corruption from
pointer arithmetic error, toolbar popup menus silently ignoring
selections, LDIF import using uninitialized pointer, address book import
silently reporting failure as success, unmappable characters vanishing
instead of showing a placeholder, Win32 AltGr keyboard and window
placement fixes, SMIME base64 encoding safety improvements, and Linux
font menu caching (updated to show modern fonts instead of only legacy
X11 bitmap fonts).

### Changed

- RFC 8098 MDN compliance: MDN messages now use null envelope sender
  (`MAIL FROM:<>`) to prevent DSN bounce loops, remove internal
  hostname/IP from the Reporting-UA field for privacy, conditionally
  emit Original-Message-ID only when the original has one, and use
  RFC-correct case-sensitive local-part comparison for the
  Disposition-Notification-To vs Return-Path security check.
- Improve format=flowed reply quoting: replies to flowed messages now
  join soft-wrapped paragraphs before re-quoting, and alternative
  quote markers used by some mail clients (`|`, `#`) are recognized
  and normalized to the user's configured reply prefix (RFC 3676).
  Spaces at the start of lines are kept, also in text that is quoted
  again, and a line of a quote that has become too long stays quoted
  when it is wrapped.
- The flag called "Important" is now called "Flagged". Many other
  clients call it "Flagged", "Starred" or similar. "Important" is the
  name of the mark that servers give to messages (see below). Some menus
  on macOS still have the old name.
- Columns with addresses are sorted by the name that is shown, not by the
  last name.
- Mulberry does not send a plain password to an SMTP server without
  encryption, unless the server is on the same computer (RFC 4954).
- Mulberry asks before it rebuilds the damaged index of a local mailbox,
  as flags and labels are lost by this. "Cancel" leaves the files as
  they are.
- If the identity is set to "Choose Later", a rule that replies, forwards
  or redirects by itself keeps the copy in the mailbox that the server
  marks for sent messages. If you apply the rule yourself, Mulberry asks.
- On Linux, show text in all alphabets with its real characters, taken
  from the installed fonts, in lists, messages and drafts. A character
  that no installed font has is shown as its code, `[U+XXXX]`. Arabic
  and Hebrew letters are not joined yet, and run from left to right.
- On Linux, show emoji and symbols in colour. Preferences > Display >
  Styles also has black and white, and ASCII text: common emoji as
  emoticons (`[:)]` for 😊, `[<3]` for ❤️), others with their CLDR
  short names (`[:waving hand:]` for 👋), and curly quotes, dashes and
  styled letters as plain ones. Text is used if no colour emoji font is
  installed, and always when printing. Only the display changes: copied
  and sent text keeps the real characters.
- On macOS and Windows, "Emoji as ASCII Text" in Preferences > Display >
  Styles shows the same ASCII text in lists, calendars and messages
  being read. It is off by default, and the system then draws emoji its
  own way. Not compiled or tested yet. Known limits:
  - Text copied from a message, or selected in it to quote in a reply,
    is the ASCII text. Replies with nothing selected, forwarded and
    saved messages keep the real characters.
  - Find in a message looks for the ASCII text, not the emoji.
  - Drafts, window titles, menus, other text fields and the header
    summary added when printing still show emoji.
  - A message that is already open may have to be opened again after
    the setting is changed.
- Hide HTML elements with inline `display:none` style. Prevents
  preheader text, hidden tracking content, and soft-hyphen padding
  from being rendered as visible text in HTML messages. Handles
  nested same-name tags, void elements (img, br, etc.), and
  multi-line tags correctly.
- Use `aria-label` and `title` attributes as fallback for image
  alt text in HTML messages, before falling back to the filename.
- Replace custom XML parser with system libxml2 for CalDAV, CardDAV,
  WebDAV, and address book XML parsing. Adds XXE protection, entity
  expansion limits, and network access blocking. The custom parser
  (XMLSAXSimple) remains available as fallback via --without-libxml2.
- IMAP APPENDLIMIT extension (RFC 7889). Parse server-advertised
  maximum message size from CAPABILITY and STATUS responses. Reject
  oversized APPENDs before transmission with a clear error message.
- IMAP LIST-EXTENDED (RFC 5258). Extended LIST command with selection
  and return options. Replaces LSUB with `LIST (SUBSCRIBED)` for
  accurate subscription flags. Parses `\Subscribed`, `\NonExistent`
  attributes, CHILDINFO extended data, and OLDNAME extended data
  (RFC 9051 §6.3.9.7) for server-pushed rename/delete notifications.
- IMAP LIST-STATUS (RFC 5819). Combines STATUS data into LIST
  responses, retrieving message counts for all mailboxes in a single
  round-trip instead of individual STATUS commands per mailbox.
- IMAP STATUS=SIZE (RFC 8438). Server-reported mailbox storage size,
  replacing the expensive manual fetch-all-sizes calculation. Mailbox
  size field widened to 64-bit for 63-bit RFC compliance.
- IMAP SEARCHRES (RFC 5182). Save search results on server via
  SEARCH RETURN (SAVE ALL), reference with `$` in subsequent COPY,
  MOVE, STORE, FETCH, and EXPUNGE commands. Avoids retransmitting
  large result sets. Safety check ensures `$` only used when the
  command set matches the saved results exactly.
- IMAP SORT=DISPLAY (RFC 5957). DISPLAYFROM and DISPLAYTO sort
  keys for server-side display name sorting. The "From / To" column
  uses them if the headers of some messages have not been downloaded:
  DISPLAYTO for Sent/Copy-To mailboxes and DISPLAYFROM for all others.
  If all headers are there, Mulberry sorts by itself, in the same order,
  and looks at the sender of each message.
- IMAP ESORT + CONTEXT=SEARCH (RFC 5267). Compact ESEARCH-format
  responses for SORT and SEARCH commands with COUNT, MIN, MAX
  return data. CONTEXT=SEARCH enables live-updating search views:
  when a mailbox filter is active, the server pushes incremental
  ADDTO/REMOVEFROM notifications as messages change, and new matches
  are added to the view without re-searching. Messages that no longer
  match stay until the view is changed. Includes CANCELUPDATE
  command, NOUPDATE response code handling, and PARTIAL response
  parsing. CONTEXT=SORT intentionally deferred (near-zero server
  adoption). Tested against Dovecot.
- IMAP WITHIN (RFC 5032). OLDER and YOUNGER search keys for
  date-relative searches (e.g., messages from the last N days).
  "is within" also accepts hours.
- IMAP IDLE (RFC 2177). Server-push notifications replacing NOOP
  polling. Delivers new mail notifications in under one second.
  Re-IDLEs at the configured tickle interval (default 25 minutes,
  under the RFC 2177 29-minute recommendation). Falls back to
  NOOP polling on servers without IDLE support. If another program
  removes a message at the moment a command is chosen, the numbers of
  the messages are corrected first.
- IMAP BINARY (RFC 3516). Server-side CTE decoding for FETCH,
  eliminating client-side base64/QP decoding and reducing
  attachment bandwidth by ~25%. Includes literal8 (~{size})
  response parsing.
- IMAP MULTIAPPEND (RFC 3502). Upload multiple messages in a
  single APPEND command with server-guaranteed atomicity. Reduces
  round-trips when copying messages between servers. Falls back to
  individual APPENDs on servers without MULTIAPPEND support.
- IMAP SPECIAL-USE (RFC 6154). Parse server-advertised special-use
  mailbox attributes (\Drafts, \Sent, \Trash, \Junk, \Archive,
  \All, \Flagged) from LIST responses. Auto-configures identity
  Copy-To from \Sent, and the Drafts and Junk mailboxes of each account
  from \Drafts and \Junk, when not already configured. This is done
  once for each account, so that later changes, such as "None", are
  kept. If Mulberry asks where to keep the copy of a message you send,
  the mailbox for sent messages is selected already the first time.
  Adds preferences for the Drafts and Junk mailboxes of each
  account, which cannot yet be changed on macOS. Supports both the RETURN
  (SPECIAL-USE) option and the selection
  option. This completes all 15 mandatory IMAP4rev2 extensions.
- IMAP REPLACE (RFC 8508). Atomic draft message replacement,
  eliminating duplicate drafts when saving repeatedly. Falls back
  to APPEND + delete on servers without REPLACE support. Draft UID
  persisted across sessions in local safety-save files on all
  platforms.
- Server-side draft auto-save, available on servers that support
  UIDPLUS (RFC 4315). When a per-account Drafts mailbox is
  configured (manually or auto-detected via SPECIAL-USE), periodic
  auto-save now saves to the server in addition to local disk, if
  something was changed. Uses REPLACE for atomic updates when
  available, APPEND + UID EXPUNGE otherwise. This copy is removed
  when the message is sent or closed without saving. Drafts that the
  user saved are never replaced. 5-minute throttle prevents
  excessive server saves. Messages that will be encrypted are only
  saved to local disk. Identity, signature, signing, and encryption
  settings persist in local safety-save files for crash recovery
  (all platforms).
- IMAP $Important keyword and \Important special-use attribute
  (RFC 8457). Recognizes server-assessed message importance
  (distinct from user-set \Flagged). Shown in a column of its own that
  can be sorted, and available in the Flags menus, rules, searches and
  labels. New lists have the column after the attachments, existing
  ones keep their columns. The column is not yet shown on macOS. Keyword
  preserved across COPY, MOVE, APPEND, and REPLACE operations.
- IMAP Response Codes (RFC 5530). Human-readable explanations for
  17 standard error response codes (AUTHENTICATIONFAILED, NOPERM,
  OVERQUOTA, NONEXISTENT, etc.) appended to server error messages.
- HTTP Content-Encoding support (RFC 9110 §8.4/§12.5.3). All
  CalDAV, CardDAV, and WebDAV preferences traffic now requests
  compressed responses. Supports gzip/deflate (always available
  via zlib), Brotli (RFC 7932, optional), and Zstandard (RFC 8878/
  9659, optional). Reduces HTTP bandwidth by 60-80%. Legacy
  x-gzip/x-deflate aliases accepted per RFC 9110.
- IMAP CONDSTORE + QRESYNC (RFC 7162). Per-message modification
  sequence tracking and quick mailbox resynchronization. ENABLE
  CONDSTORE/QRESYNC sent after login. MODSEQ tracked per message,
  HIGHESTMODSEQ tracked per mailbox from SELECT, STATUS, and
  FETCH responses. Incremental flag sync via CHANGEDSINCE FETCH
  on reconnection, with automatic fallback to full re-fetch if
  UIDVALIDITY changes or the server reports NOMODSEQ. QRESYNC
  SELECT parameter sends last-known UIDVALIDITY, HIGHESTMODSEQ,
  and cached UIDs so the server returns only VANISHED UIDs and
  changed flags in one round-trip. VANISHED response parsing
  handles both historical (EARLIER) and real-time expunges.
  CLOSED response code for mailbox switching under QRESYNC.
  MODSEQ and HIGHESTMODSEQ persisted in offline cache (format
  version 0x0C). On reconnection, a mailbox whose cached messages
  all have known UIDs resynchronises in one round trip, sub-second
  on servers that support QRESYNC (e.g. Dovecot, Cyrus IMAP,
  Stalwart); otherwise its message list is reloaded.
- IMAP COMPRESS=DEFLATE (RFC 4978). Reduces IMAP bandwidth by
  60-75% using zlib compression. Activated automatically after
  login when the server supports it. Includes decompression bomb
  protection and graceful fallback on failure.
- IMAP INPROGRESS (RFC 9585). Server progress notifications for
  long-running commands displayed in the status bar.
- SMTP PIPELINING (RFC 2920). Send MAIL FROM and RCPT TO commands
  in a single batch, reducing latency by (N-1) round-trips for N
  recipients. Falls back to synchronous on servers without support.
- SMTP CHUNKING + BINARYMIME (RFC 3030). Send messages via BDAT
  command instead of DATA, eliminating dot-stuffing overhead.
  Non-text attachments sent with binary content-transfer-encoding
  when the server supports BINARYMIME, saving ~33% bandwidth by
  skipping base64 encoding. Multiple BDAT chunks pipelined when
  the server also supports PIPELINING (RFC 2920). Falls back to
  traditional DATA on servers without CHUNKING support.
- SMTP BURL extension (RFC 4468). Forward-without-download
  submission: detect BURL capability with "imap" argument in EHLO
  response, send BURL command with IMAP URL and LAST marker,
  interleave with BDAT when CHUNKING is available. Completes the
  SMTP side of the Lemonade profile.
- IMAP CATENATE extension (RFC 4469). When a message is forwarded or
  redirected, the server puts its copy together from the new text and
  the attachments it already has. They are not downloaded and uploaded
  again for that. If the server refuses, or the attachments are in
  another account, the copy is stored in the ordinary way.
- IMAP $SubmitPending and $Submitted keywords (RFC 5788 §3.4.3-
  3.4.4, RFC 5550 §5.10). Track message submission state: awaiting
  ($SubmitPending), being submitted ($SubmitPending + $Submitted),
  submitted ($Submitted). Atomic state transitions via CONDSTORE
  UNCHANGEDSINCE. Completes all seven RFC 5788 registered keywords.
- Lemonade Profile (RFC 5550). All 27 mandatory extensions now
  implemented (IMAP: CATENATE, URLAUTH, URL-PARTIAL, BINARY,
  CONDSTORE, QRESYNC, ENABLE, COMPRESS, SORT, ESEARCH, ESORT,
  CONTEXT, IDLE, NOTIFY, NAMESPACE, UIDPLUS, LITERAL+, SASL-IR,
  I18NLEVEL, STARTTLS; SMTP: BURL, 8BITMIME, PIPELINING, CHUNKING,
  BINARYMIME, SIZE, DSN, ENHANCEDSTATUSCODES, AUTH, STARTTLS;
  keywords: $Forwarded, $SubmitPending, $Submitted).
  fcc-via-BURL optimization (RFC 5550 §8.6): when the SMTP server
  supports BURL and the IMAP server supports URLAUTH, sent messages
  are uploaded once to the Sent folder and submitted via BURL URL
  reference, eliminating the traditional double upload. Automatic
  transparent fallback to DATA/BDAT if BURL fails. $SubmitPending
  and $Submitted flags track submission state on the fcc copy per
  RFC 5550 §5.10. Queued mail is sent this way as well: its copy is
  saved in the Sent folder when it is put in the queue. Attachments
  that are on the mail server already are downloaded only if the
  message could not be sent from the copy. Messages with blind copies
  are always sent the traditional way.
- A message whose copy in the Sent folder is still waiting to be sent
  has the sign of a draft, and opens as a draft with "Send". While it is
  in the queue of this Mulberry, or another program is sending it, it
  opens as an ordinary message.
- Links to mailboxes and messages (imap:, RFC 5092) open in Mulberry if
  they belong to one of the user's accounts. A link with a search shows
  the messages found. Mulberry never logs in to an unknown server
  because of a link. "Copy Link" in the Message menu puts a link to the
  message on the clipboard.
- "Withdraw Links..." in the properties of a mailbox makes all links
  invalid that let others read messages in it without the password (RFC
  4467).
- On macOS, "Copy Link" and "Withdraw Links..." are not yet in the
  menus.
- SMTP Enhanced Status Codes (RFC 2034/3463). Parse x.y.z status
  codes from SMTP responses for detailed error diagnostics with
  full RFC 3463 status code registry.
- $Forwarded and $MDNSent flags in the Flags context menu and main
  menu, with keyboard shortcuts (Alt+Ctrl+6/7). Forwarded messages
  show a right-pointing arrow in the message list flags column,
  mirroring the left-pointing arrow for answered messages.
- "Reflow Lines" command in compose window (context menu and Draft
  menu). When replying to messages where the quoting merged items
  that should be separate (e.g., numbered lists), the user can
  manually insert line breaks, select the text, and trigger Reflow
  Lines to properly re-wrap with correct quote prefixes. Handles
  multiple quote depths.
- Fix text selection after Wrap/Unwrap/Quote/Unquote/Requote/Reflow
  and Shift operations in the compose window. The selection used
  UTF-8 byte count instead of character count, causing the selection
  to overflow into subsequent text when non-ASCII characters were
  present. Fixed on all platforms (Linux, Win32, macOS).
- If an SMTP server refuses a recipient, the alert names every
  recipient that was refused, with the server's answer.
- Fix filter rules using COPY+DELETE instead of atomic MOVE (RFC
  6851) when moving messages. MOVE was implemented but the filter
  pipeline was never updated to use it.
- Fix Y2038 timestamp truncation. All serialized time_t values in
  offline cache, sync metadata, and calendar/address book XML now
  use 64-bit representations. Offline cache date fields use 8-byte
  big-endian format. SIndexHeader timestamps use Hi/Lo uint32_t pairs.
  Calendar/address book sync timestamps serialized via text to bypass
  XMLLib's int32_t truncation. SetLastSync API chain changed from
  unsigned long to time_t for cross-platform correctness. CICalendar
  and vCard DaysSince1970 and duration arithmetic widened to int64_t.
- Timezone database updated from 2008 (tzdata2008i) to current IANA
  data. Timezone files are now generated at build time from the latest
  IANA source via vzic, so they stay current with each build. Fixes
  18 years of DST rule changes affecting calendar operations.
- Recognise time zones with unknown names, such as "Customized Time
  Zone" in invitations from Outlook, by their rules. They are replaced
  by the user's own time zone if that has the same rules, and by the
  main one with these rules otherwise.
- Default new accounts to Implicit TLS (RFC 8314). New IMAP, POP3,
  SMTP, CalDAV, CardDAV, and WebDAV accounts now use SSL/TLS on the
  dedicated secure port (993, 995, 465, 443) instead of connecting
  in cleartext. Existing accounts are unaffected.
- Change default SMTP submission port from 25 to 587 (RFC 6409).
  Port 25 is the MTA relay port, commonly blocked by ISPs. Port 587
  is the standard submission port for email clients. Existing accounts
  keep port 25.
- Rename TLS security options to match modern terminology (Thunderbird
  convention). "SSLv23" → "SSL/TLS", "STARTTLS - TLSv1" → "STARTTLS".
  The legacy SSLv3 and STARTTLS-SSL variants are hidden from the UI as
  they are functionally identical with modern OpenSSL. Existing
  preferences files are read correctly. Updated on Linux and Win32;
  macOS labels are in binary PowerPlant resources (PPob) and cannot
  be updated without macOS build tools.
- Update IMAP QUOTA from RFC 2087 to RFC 9208. Quota values now use
  64-bit integers (was platform-dependent `long`), and the capability
  check recognizes both `QUOTA` (RFC 2087) and `QUOTA=RES-*` (RFC 9208)
  capability strings. The existing quota UI already supported arbitrary
  resource types, so no display changes were needed.
- Require STARTTLS capability advertisement before attempting STARTTLS
  upgrade (RFC 8314). Previously, Mulberry issued the STARTTLS command
  without checking whether the server advertised the capability in IMAP,
  ACAP, and SIEVE. SMTP already checked correctly.
  An alert says when a server does not offer it, and nothing is sent.
- Preserve unrecognized ACL rights on edit roundtrip (RFC 4314).
  Servers using RFC 4314 rights (t, e, x, k) instead of RFC 2086
  (d, c) had these rights silently stripped when editing mailbox
  permissions. Now preserved and merged back.
- Modernize Debian packaging with desktop entry, AppStream metadata,
  updated dependencies, and lintian compliance.
- Add `mulberry(1)` man page covering all command-line options,
  supported protocols, external editor integration, and environment
  variables.
- System timezone detection for calendar default. Calendar events
  no longer default to US/Eastern (the original developer's personal
  timezone). Reads from /etc/localtime symlink (Linux, macOS) with
  /etc/timezone fallback (Debian/Ubuntu). Falls back to UTC.
  Win32: deferred (requires CLDR windowsZones.xml mapping table).
- IMAP STATUS DELETED attribute (RFC 9051). Parse the count of
  \Deleted-flagged messages from STATUS and LIST-STATUS responses, and
  show it in the properties of mailboxes that are not open. Requested
  from servers with IMAP4rev2.
- Enforce LOGINDISABLED capability (RFC 9051 §6.2.3). Client no
  longer sends LOGIN when the server advertises LOGINDISABLED.
- Enforce TLS 1.2 minimum (RFC 8996, RFC 9051 §11.1). TLS 1.0 and
  1.1 are now disabled via SSL_OP_NO_TLSv1 and SSL_OP_NO_TLSv1_1.
- TLS Server Name Indication (SNI). The server hostname is now
  sent during the TLS handshake for virtual hosting compatibility.
- PREAUTH rejected on cleartext ports when STARTTLS is required
  (RFC 9051 §7.1.4). Previously, PREAUTH was accepted regardless
  of TLS state, bypassing encryption for the entire session.
- ALERT response codes filtered before TLS or authentication is
  established (RFC 9051 §11.3), preventing MITM injection of
  fake alerts on unauthenticated cleartext connections.
- RFC822.SIZE and literal sizes now parsed as 64-bit values per
  RFC 9051 Appendix D (63-bit number64).
- UIDNOTSTICKY, NOTSAVED, BADCHARSET, and HASCHILDREN response
  codes parsed (RFC 9051 §7.1). NOTSAVED clears the saved search
  result variable. Mailboxes with UIDNOTSTICKY are not synchronised, as
  their messages get new numbers each time.

- PGP/MIME compliance overhaul (RFC 3156, 9580, 9787, 9788, 1847).
  Comprehensive audit and remediation of Mulberry's PGP/MIME
  implementation against five RFCs governing email cryptographic
  security. Key changes:
  - GPG status parsing rewritten to handle all verification statuses
    (GOODSIG, BADSIG, EXPSIG, EXPKEYSIG, REVKEYSIG, ERRSIG, VALIDSIG,
    NEWSIG), all trust levels (UNDEFINED through ULTIMATE), decryption
    status (DECRYPTION_OKAY/FAILED/INFO), signing status (SIG_CREATED),
    and key status (KEYEXPIRED, KEYREVOKED, NO_SECKEY). Fixes the
    "Unhandled signal" error to report actual signal names.
  - Dynamic micalg derivation: the digest algorithm is no longer
    hardcoded (was SHA-256). GPG now chooses the hash based on key
    type and user configuration. The micalg parameter is derived
    dynamically from GPG's SIG_CREATED status output, supporting
    SHA-256, SHA-384, SHA-512, SHA-224, SHA3-256, SHA3-512, and
    all other registered OpenPGP hash algorithms.
  - Unified Cryptographic Summary replaces the separate "Signature:
    OK" and "Decrypted: OK" status lines with a single clear
    indicator: signed messages show the signer identity, encrypted
    messages show their encryption status, and combined messages
    show both. Failed signatures no longer display alarming red
    banners — they are treated as unprotected (same as unsigned),
    per RFC 9787 §6.4. The "Verify" command shows the reason. Trust
    level, key expiry, weak algorithm, and From mismatch warnings use
    a cautious indicator.
  - Header Protection (RFC 9788). User-facing headers (Subject,
    From, To, Cc, Date, Reply-To) are cryptographically protected
    inside encrypted messages. Signed messages set the `hp=clear`
    parameter; full protected header injection for signed-only
    messages is pending. Encrypted messages
    apply the baseline Header Confidentiality Policy: the outer
    Subject is replaced with "[...]" while the real Subject is
    protected inside the encrypted payload. HP-Outer headers
    document the composer's confidentiality choices. Legacy Display
    Elements provide backward compatibility with older clients.
    On receive, protected headers are compared with outer headers
    and From mismatches are flagged.
  - Reply-to-encrypted protection. Replying to an encrypted message
    now auto-enables encryption and signing. Disabling either shows
    a non-suppressible warning. Quoted text from encrypted originals
    is prefixed with "[Originally encrypted content]" to make the
    provenance visible to the recipient.
  - Inline PGP signature verification disabled per RFC 9787 §6.2.3.1
    (prevents signature spoofing attacks). Inline PGP decryption
    retained with content isolation per RFC 9787 §6.2.3.2.
  - Encrypt-only mode eliminated. Encryption now always includes
    signing (RFC 9787 §5.3). UI three-state selector deferred.
  - Bcc recipients excluded from encryption keylists to prevent
    key ID leakage in PGP packets (RFC 9787 §9.4.1). Per-Bcc
    separate-copy encryption pending.
  - Trailing whitespace stripped from encrypted payloads (RFC 3156 §5
    step 4). It is kept in signed text, so that the separator of a
    signature ("-- ") is still recognised.
  - Signed data written with CRLF line endings (RFC 3156 §5 step 1),
    with gpg text mode (-t) retained as defense-in-depth.
  - Signed messages always use UTF-8 encoding regardless of the
    "Always Unicode" preference (RFC 9580 §5.2.4). Non-UTF-8
    text parts are transcoded before signing.
  - "From " lines, 8-bit bytes and white space at the end of lines in
    signed text parts force Quoted-Printable encoding (RFC 3156 §3, §5).
  - GPG Version armor header suppressed (RFC 9580 §6.2.2.1) to
    minimize metadata leakage.
  - Passphrase buffers cleared via explicit_bzero after use
    (prevents compiler optimization of the clear).
  - Unified exit-status handling for GPG subprocess on all
    platforms (Linux, macOS, Win32). Fixes signatures from
    untrusted keys being reported as verification failures on
    Linux (was correct on Win32).
  - Signature and encrypted data parts now include Content-Description,
    Content-Disposition, and filename parameters for interoperability
    with MUAs that lack PGP/MIME-aware rendering.
  - Signature part Content-Type validated against multipart/signed
    protocol parameter before verification.
  - Weak hash algorithm detection: signatures using MD5, SHA-1,
    or RIPEMD-160 trigger a warning (RFC 9580 §9.5).
- On Linux, saved window sizes and positions, column widths and pane
  splits are stored in 96 dpi units, so they keep their proportions
  when the DPI changes. Values saved by an earlier version are read as
  96 dpi values: on a screen above 96 dpi they open larger than
  before, in step with the larger layout.
- The text caret on Linux is black, as on Mac and Windows (it was red).
- On Linux, every part of the build uses the compiler and linker flags
  it is given (`CFLAGS`, `CXXFLAGS`, `CPPFLAGS`, `LDFLAGS`). Before,
  almost everything was built without optimisation, and parts of it
  without hardening.

### Added

- Header Protection for cryptographic email (RFC 9788). Protects
  email headers (Subject, From, To, Cc, Date, Reply-To) inside
  encrypted MIME structures, providing Subject confidentiality
  for encrypted messages. Implements the baseline Header
  Confidentiality Policy, HP-Outer header fields, and Legacy
  Display Elements for backward compatibility. On receive,
  protected headers are compared with outer headers and
  mismatches are flagged. Signed-only protected header injection
  pending. See the PGP/MIME compliance overhaul entry above for
  full details.
- IMAP OBJECTID extension (RFC 8474). Persistent server-assigned
  identifiers for mailboxes (MAILBOXID) and messages (EMAILID,
  THREADID) that survive renames, copies, and moves. MAILBOXID
  parsed from SELECT/EXAMINE, CREATE, and STATUS responses. Favourites
  and offline copies follow mailboxes that are renamed by other
  programs, if the server can list the IDs (LIST-STATUS). Mailboxes that
  rules use must be changed by hand.
  EMAILID and THREADID fetched automatically with message summaries
  when the server advertises the OBJECTID capability. EMAILID and
  THREADID SEARCH keys supported. THREADID NIL handled for servers
  without threading support.
- IMAP SEARCH=FUZZY extension (RFC 6203). Server-side inexact/fuzzy
  matching for SEARCH commands. The FUZZY search key wraps any other
  search criterion, allowing the server to perform implementation-
  defined matching (stemming, phonetic, typo tolerance). RELEVANCY
  score-list parsed from ESEARCH responses. "Also find similar words"
  in the search window is shown if the server supports it. RELEVANCY
  sort key and score display deferred.
- "Verify Address" in the menu of the address field of a draft. Asks the
  outgoing mail server whether the address exists (VRFY, RFC 5321).
  Many servers do not tell.
- On macOS, the menus and the search window do not yet have the new
  commands and choices ("Important", junk, "Date Saved", similar words,
  "Verify Address").
- On Linux, messages can be printed from the list and by rules.
- IMAP SAVEDATE extension (RFC 8514). Server-reported date when a
  message was saved in its current mailbox (distinct from INTERNALDATE,
  which can be set arbitrarily on APPEND or copied on COPY/MOVE).
  Includes SAVEDBEFORE, SAVEDON, SAVEDSINCE, and SAVEDATESUPPORTED
  search keys. "Date Saved" can be chosen in searches and rules if the
  server supports it.
- IMAP URLAUTH extension suite: full IMAP URL parser/builder (RFC 5092),
  URLAUTH authorization (RFC 4467) with GENURLAUTH, URLFETCH, and
  RESETKEY commands, extended URLFETCH for binary and converted parts
  (RFC 5524, URLAUTH=BINARY capability), generic access identifiers
  (RFC 5593), and URL-PARTIAL capability (RFC 5550).
- SCRAM-SHA-1 and SCRAM-SHA-256 authentication plugins (RFC 5802,
  RFC 7677). SASL challenge-response authentication with salted
  password hashing and mutual server verification. Includes channel
  binding support (RFC 9266): tls-exporter for TLS 1.3+, tls-unique
  for TLS 1.2 with Extended Master Secret. Automatic -PLUS negotiation
  when the server advertises channel binding support. SASL-IR (RFC 4959)
  for single-round-trip authentication on capable IMAP servers.
- IMAP TRYCREATE handling (RFC 9051 §7.1). When COPY, MOVE, APPEND,
  REPLACE, or MULTIAPPEND targets a deleted mailbox, prompt the user
  to recreate it and retry. Covers same-server and cross-account paths.
  Also offer to recreate when SELECT fails on a mailbox deleted by
  another client while Mulberry was running.
- IMAP $Junk/$NotJunk/$Phishing keyword support (RFC 9051 §2.3.2).
  Parse, store, and send the standard junk classification keywords.
  Enforce mutual exclusivity: if both $Junk and $NotJunk are present,
  treat as neither (MUST). SBitFlags widened from `unsigned long` to
  `uint64_t` for cross-platform correctness (keywords use bits 32-34).
  Offline cache updated to persist 64-bit flags.
  "Mark as Junk" sets $Junk and moves the message to the junk mailbox
  of the account. In the junk mailbox, "Not Junk" sets $NotJunk and
  moves the message back to INBOX. The Flags menus only set the
  keywords. Messages marked as junk have a sign in the list, and all
  three keywords can be searched for. Messages marked as both junk and
  phishing show a warning, and Mulberry asks before it opens a link in
  them.
- IMAP NOTIFY extension (RFC 5465). Server-pushed mailbox change
  notifications replacing periodic STATUS polling. Monitors subscribed
  mailboxes for message changes and personal namespace for hierarchy
  changes (create, delete, rename, subscribe). IDLE without a selected
  mailbox is enabled when NOTIFY is active so the main connection
  receives pushed events in real-time. Handles NOTIFICATIONOVERFLOW
  by falling back to polling, and BADEVENT by retrying with the
  server's supported event subset. Servers without NOTIFY continue
  with the existing polling flow unchanged.
- POP3 SYS/AUTH response codes (RFC 3206). Parse structured error
  codes from POP3 servers to distinguish authentication failures
  from temporary and permanent server errors.
- IMAP internationalization (RFC 5255). The server is asked to use the
  language of the user for its messages, before and after login, and to
  sort in the order of that language. Detects LANGUAGE, I18NLEVEL=1, and
  I18NLEVEL=2 capabilities, and handles the BADCOMPARATOR response code.
  I18NLEVEL=2 implies I18NLEVEL=1 (superset). NAMESPACE TRANSLATION is
  not shown.
- IMAP4rev2 capability negotiation (RFC 9051). Mulberry detects
  IMAP4rev2 in server CAPABILITY, sends ENABLE IMAP4rev2 when both
  rev1 and rev2 are advertised, and activates rev2-specific behavior:
  STATUS omits deprecated RECENT and adds DELETED, SEARCH omits
  CHARSET (UTF-8 default), LSUB replaced by LIST (SUBSCRIBED),
  deprecated SEARCH keys (RECENT/NEW/OLD) substituted. Folded-in
  extension flags set for pure rev2 servers. LIST \Remote attribute
  parsed as unselectable (no referral support).
- IMAP STATUS APPENDLIMIT (RFC 7889). Per-mailbox append size limits
  requested in STATUS when the server advertises APPENDLIMIT without a
  value.
- IMAP ENABLE extension (RFC 5161). Capability detection and
  scaffolding for CONDSTORE/QRESYNC activation.
- IMAP CHILDREN extension (RFC 3348). Parse \HasChildren and
  \HasNoChildren LIST attributes for accurate hierarchy display.
  The constants and flag bits already existed but parsing was
  disabled.
- IMAP ESEARCH extension (RFC 4731). When the server advertises
  ESEARCH, search results are returned in compact sequence-set
  format instead of individual message numbers. Prerequisite for
  MULTISEARCH (RFC 7377, cross-mailbox search).
- SASL-IR initial response (RFC 4959). When the server advertises
  SASL-IR, Mulberry sends the initial authentication data on the
  same line as the AUTHENTICATE command, eliminating one round-trip.
- IMAP MOVE command (RFC 6851). When moving messages between folders
  on the same account, Mulberry now uses the atomic MOVE command
  instead of COPY + flag \Deleted. This prevents duplicate messages
  if the connection drops mid-operation. MOVE is mandatory in
  IMAP4rev2 and supported by all major servers. Cross-account moves
  (between different IMAP servers) continue to use COPY + DELETE
  as before — the operation remains completely transparent.
- $Forwarded keyword (RFC 9051). Source messages are now flagged with
  the $Forwarded IMAP keyword after forwarding, so other clients and
  the server can distinguish forwarded from merely-read messages.
  Analogous to the existing \Answered flag set on replies.
- 64-bit Linux support (x86_64 / LP64). Mulberry now builds and runs
  correctly on 64-bit systems. This required fixing type sizes in
  offline cache file formats, network protocol buffers, plugin
  interfaces, binary file format parsers (AppleSingle/BinHex), and
  pointer-to-integer storage throughout the codebase.
- OpenSSL 1.1 through 3.x support via dynamic loading. Mulberry
  detects the installed OpenSSL version at runtime and uses the
  appropriate API, supporting all three major OpenSSL generations
  (pre-1.1, 1.1-2.x, and 3.x).
- GCC 13+ and Clang 18+ compatibility (C++17 standard).
- libsodium dependency for cryptographic primitives: keyring
  encryption (Argon2id + XChaCha20-Poly1305), random byte
  generation (Message-ID, MIME boundaries, UIDValidity), and
  BLAKE2b hashing (POP3 UIDL). Replaces use of OpenSSL MD5 and
  RC4, which are deprecated in OpenSSL 3.x. Messages left on a POP3
  server by an earlier version are still recognised.
- Add delsp=yes to outgoing format=flowed messages, as recommended by
  RFC 3676. Mulberry already supported format=flowed for both sending
  and receiving, but without delsp, which caused trailing spaces in
  soft-wrapped lines when viewed by non-flowed clients. Outgoing
  messages now display cleanly in all mail clients.
- Strip accumulated reply/forward subject prefixes in other languages
  (Sv:, AW:, Rif:, etc.) back to a single `Re:` or `Fwd:`, per
  RFC 5322 section 3.6.5. Ships with 28 common prefixes across major
  languages. The prefix list is configurable by editing the preferences
  file directly; a preferences UI has not yet been implemented.
- IMAP ID extension (RFC 2971). Mulberry identifies itself to the
  server, and parses the server's ID response (name, version,
  vendor) for display in server properties.
- User-Agent header on all HTTP requests (CalDAV, CardDAV, WebDAV).
- Compose key and dead key support on Linux. Accented character
  input (e.g., AltGr+e for é) now works throughout the application.
  Limited to characters available in ISO 8859-1 (Western European) due
  to JX toolkit constraints; Eastern European and other accented
  characters beyond Latin-1 are not supported via compose sequences.
- Fix clipboard on Linux. What is copied and what is selected with the
  mouse are kept apart, as is usual on Linux: Cut, Copy and Paste by
  key or menu use the CLIPBOARD X11 selection, selecting and the
  middle mouse button use PRIMARY. Selecting text no longer replaces
  what was copied. Paste in the menus of a draft also works if "Smart
  URL Paste" is off. Non-ASCII text (accented characters, CJK, etc.) is
  handled correctly via UTF8_STRING negotiation, with automatic
  UTF-8 detection for sources that return UTF-8 data as XA_STRING.
  CRLF line endings from external clipboard sources are normalized.
- Fall back to xdg-open for opening attachments on Linux when no
  mailcap entry matches the MIME type. Previously, attachments with
  no mailcap match (notably application/octet-stream) simply could
  not be opened. Mailcap entries, when present, still take precedence.
- Fall back to xdg-open for opening URL links on Linux when no
  url.helpers mapping exists. Previously, clicking a link in a
  message body did nothing on modern systems where url.helpers
  files are not configured.
- Accept bare `mailto:` URLs on the command line, so desktop mail
  handlers can launch Mulberry directly.
- ICS file import via command line and file association. Passing an
  `.ics` file to Mulberry (by command line, file manager double-click,
  or while the app is already running) imports the calendar data.
  Single-event files open the edit dialog with the event pre-filled —
  OK saves, Cancel discards. Multi-event files prompt to choose a
  target calendar from the list of active calendars (default
  pre-selected), showing the number of events and tasks to be
  imported. Events and tasks that are already in the calendar are left
  out. Registered as `text/calendar` MIME type handler.
- RFC 8601 Authentication-Results header parsing, RFC 8617 ARC chain
  consumption, and iTIP anti-spoofing. Mulberry now parses
  Authentication-Results headers added by the receiving MTA to verify
  DKIM, DMARC, and SPF authentication status. ARC (Authenticated
  Received Chain) results are read, but do not count as proof of the
  sender. When processing
  incoming calendar messages (iMIP), the sender's domain is
  checked against the authentication results — if the domain did not
  pass any authentication, the user is warned before accepting. Three
  distinct warnings guide the user: authentication failed, untrusted
  server (with configuration guidance), or missing authentication data.
  Trust is established by matching the authserv-id against the user's
  configured mail account domains (email address, IMAP server, SMTP
  server). Configurable via preferences: `Auth Results Enabled`
  (default on) and `Auth Results Trusted Servers` (empty = auto-match
  from account domains). Addresses the organizer spoofing prevention
  that the original developer marked as IMPORTANT in four separate
  iTIP receive methods.
- Laptop-friendly connection handling. When the network or server
  goes away (WiFi loss, sleep, server restart), open folders and
  tabs stay open with their cached messages, and the status line
  shows which accounts are not connected. Mulberry checks in the
  background whether the server answers again, then reconnects and
  resynchronises each open mailbox; an unreachable server no longer
  blocks the window with wait dialogs. Messages opened in the
  meantime show a note, and their text once the mailbox has
  reconnected. Retries start immediately and
  back off to every five minutes, pause while no network is up, and
  can be forced with Check Email. An account waiting to reconnect
  can be logged out. Dead connections are detected by the idle
  tickle, TCP keepalive probes (~120s on Linux) and a matching limit
  on unacknowledged data (TCP_USER_TIMEOUT). Configurable via
  preferences (`TCP Keepalive Enabled`, `Idle`, `Interval`, `Count`,
  `Reconnect Delay`, `Reconnect Delay Max`, `IDLE Retry Delay`);
  keepalive tuning on Linux (TCP_KEEPIDLE/INTVL/CNT) and macOS
  (TCP_KEEPALIVE); Windows uses the OS default pending a Winsock 2
  upgrade.
- Visual Studio 2019 build support (Win32, untested).
  Contributed by Quanah Gibson-Mount.
- IMAP UTF-8 support (RFC 9755, obsoletes RFC 6855). Negotiates
  UTF8=ACCEPT via ENABLE after login, enabling native UTF-8 mailbox
  names (bypassing modified UTF-7), UTF-8 in IMAP quoted strings,
  and CHARSET suppression in SEARCH. Handles UTF8=ONLY servers.
  Parses message/global (RFC 6532) in BODYSTRUCTURE alongside
  message/rfc822. Forces AUTHENTICATE over LOGIN when credentials
  contain non-ASCII characters (§5). Mailbox name encoding is now
  centralized through EncodeMailboxName(), which correctly skips
  modified UTF-7 for both UTF8=ACCEPT and IMAP4rev2 connections.
- PRECIS username and password preparation (RFC 8265). Usernames and
  passwords are now normalized before authentication using the three
  PRECIS profiles: UsernameCasePreserved for plaintext protocols
  (LOGIN, PLAIN, AUTH=LOGIN, HTTP Basic/Digest, LDAP bind),
  UsernameCaseMapped for SASL mechanisms that compute hashes client-side
  (CRAM-MD5, DIGEST-MD5), and OpaqueString for passwords. Processing
  includes width mapping (fullwidth/halfwidth decomposition), PRECIS
  IdentifierClass/FreeformClass validation, NFC normalization, non-ASCII
  space mapping (for passwords), and RFC 5893 Bidi Rule enforcement
  (for usernames). Full CONTEXTJ/CONTEXTO rule validation per RFC 5892
  Appendix A. New build dependency: libunistring.
- On Linux, windows, dialogs and panes follow the desktop's text DPI
  (Xft.dpi, as set by Xfce, GNOME, KDE or ~/.Xresources). Layouts,
  column widths, toolbar buttons, scroll bars, pane dividers and
  calendar views grow with the text instead of clipping it, so
  Mulberry is usable on high resolution screens. Icons use the larger
  artwork in each icon where there is one and are resampled otherwise;
  the simple ones, such as arrows, ticks and formatting buttons, have
  been redrawn for this; the text caret, underlines and the spelling
  underline grow with the text, and so do the distances a drag must
  travel. At 96 dpi and below nothing changes.

### Fixed

- Fix IMAP capability handling: refresh capabilities after login
  (RFC 9051 §6.2.2). Previous versions used pre-auth capabilities for
  the entire session, missing post-auth extensions like SORT, MOVE,
  COMPRESS, LIST-STATUS, and NOTIFY. Parse `[CAPABILITY ...]` from
  server greeting and auth OK response code when available, saving up
  to two round-trips per connection. Falls back to explicit CAPABILITY
  command when not available.
- Fix RFC 2047 encoded-word NUL byte injection (Mailsploit class).
  Strip NUL bytes and C0 control characters from decoded header
  output at the ostrstream level before C string conversion.
  Prevents display-name spoofing that bypasses DMARC. All 15
  TextFrom1522 call sites protected.
- Fix mailto: URI header injection. Restrict accepted parameters
  to safe allowlist (to, cc, subject, body per RFC 6068 §5). Strip
  CR/LF from header parameters to prevent header injection via
  percent-encoded newlines. Remove bcc acceptance and
  x-mulberry-file local file attachment parameter.
- Fix attachment filename RLO spoofing. Strip Unicode bidirectional
  control characters (U+200E-200F, U+202A-202E, U+2066-2069) from
  filenames to prevent Right-to-Left Override display attacks that
  disguise file extensions.
- Fix HTML URI scheme injection. Only create clickable links for
  known-safe URI schemes (http, https, mailto, ftp, webcal).
  Blocks javascript:, vbscript:, data:, and unknown schemes from
  being passed to the OS.
- Fix HTML base tag hijacking. Disable `<base>` href extraction
  from email HTML to prevent malicious relative URL redirection.
  Strip iframe, frame, frameset, and object tags as
  defense-in-depth.
- Fix mailto: URI fragment identifier handling and scheme parsing
  (RFC 6068 compliance). Strip fragment identifiers before parsing
  parameters. Replace fragile strtok-based scheme extraction with
  proper colon-delimited split.
- Fix LDAP STARTTLS accepting invalid certificates.
  LDAP_OPT_X_TLS_ALLOW changed to LDAP_OPT_X_TLS_DEMAND for
  STARTTLS connections, matching the SSL path which already uses
  LDAP_OPT_X_TLS_HARD.
- Fix IMAP EXISTS race condition in STORE/FETCH/COPY response
  parsers. Replace blanket try-catch with explicit bounds check
  against GetNumberFound() to avoid masking unrelated exceptions.
- Fix BOM detection for mislabeled charsets. Detect UTF-8 and
  UTF-16 byte order marks at the CCharsetManager::ToUTF8 entry
  point and override the declared charset when mislabeled.
- Fix cross-server copy losing destination UIDs. Store source-to-
  destination UID mapping in copy_uids after APPEND in the
  cross-server copy path.
- Fix CalDAV/CardDAV DELETE losing concurrent server modifications.
  DELETE requests now include an If-Match header with the component's
  ETag. The server returns 412 Precondition Failed if the item was
  modified by another client since the last fetch, instead of
  silently overwriting the change.
- Fix calendar default timezone hardcoded to US/Eastern. Now reads
  from /etc/localtime symlink (Linux, macOS) with /etc/timezone
  fallback (Debian/Ubuntu). Falls back to UTC. Win32: deferred
  (requires CLDR windowsZones.xml mapping table).
- Fix single-instance forwarding on Linux. Passing a `mailto:` URL,
  `.ics` file, or any argument to Mulberry while it is already running
  now forwards to the existing instance instead of launching a second
  one. Root cause: the MDI socket name was derived from a legacy
  `"cyrusoft-mulberry"` signature, while the running instance registered
  under `"Mulberry"` — the two never matched.
- Fix lost connections leaving folders unusable or Mulberry stuck.
  A dropped connection could leave open folders non-functional with
  no way to recover, close background tabs on return from idle, or,
  after a failed reconnect, block all further communication with the
  server. Root causes included iostream exceptions not recognized as
  network errors, dead connections reused from the connection pool,
  and an error flag that was never cleared.
- Fix O(N²) performance during bulk FETCH on large mailboxes.
  GetNumberUnseen() called CountFlags() which scanned the entire
  message list on every flag change, and MessageChanged() queued
  per-message UI tasks whose processing blocked the IMAP thread.
  On mailboxes with 100k+ messages, recovery could take 20+ minutes
  instead of seconds. Fixed by using the maintained unseen counter
  directly and suppressing per-message UI notifications during
  bulk fetch operations.
- Fix ACE_Thread_ID::operator== returning inverted result on Linux
  (macOS and Windows unaffected — they use native thread ID types).
  pthread_equal() returns non-zero for equal threads, but the
  comparison used == 0. This silently broke all mutex recursion on
  Linux: cdomutex deadlocked on re-entry (despite having full
  recursion code), and cdmutex never enforced mutual exclusion
  between threads. The architecture's implicit serialization
  (per-mailbox connections, single-threaded UI) masked the broken
  mutexes. Fixed by changing == 0 to != 0 in the ACE submodule.
- Comprehensive concurrency audit fixing 21 crash sites in CMbox
  where mOpenInfo->mMsgMailer was dereferenced without protection
  against concurrent mailbox close. Applied Cyrus's OpenIfOpen()
  refcount pattern (previously used on only 2 methods) to all
  methods that do network I/O through the per-mailbox connection
  clone. Also fixed: Recover() deleting messages without notifying
  open windows (dangling CMessage pointers), sPeriodics vector
  data race, TCPSelectYield/TLSReceiveData yield guards,
  and a TCPSendData arithmetic bug.
- Fix TLS teardown crash during search. SSL_connect/SSL_read/
  SSL_write loops yield to process UI events; if the connection
  is torn down by another thread during the yield, the SSL
  object becomes NULL. Guard all three TLS operations against
  connection teardown during yield.
- Fix crash when cancelling timezone "Other..." dialog on Linux.
  The CTimezonePopup::mOldValue member was uninitialized, causing
  the popup to use a garbage index value on cancel. Also fix
  the "Other..." dialog not appearing immediately in the event
  editor (was deferred until form read).
- Fix SMTP AUTH EXTERNAL sending empty base64 instead of "=" for
  zero-length initial response. Fix missing re-EHLO after successful
  AUTH (server capabilities may change). Differentiate 4xx temporary
  failures from 5xx permanent failures in SMTP queue handling.
- Fix offline flag sync using wrong flag for draft messages (IsDraft
  check used IsAnswered value — copy-paste error in SyncRemote).
- Fix mailbox hierarchy search silently broken: unsigned loop variable
  made the search condition always false, so new mailboxes were never
  found in existing hierarchies (OpenMbox).
- Fix ~300 issues found by static analysis tools (Coverity, Infer,
  CodeQL, cppcheck, clang-tidy). Notable categories: allocation/
  deallocation mismatches (strdup/malloc freed with delete[]),
  invalid iterator use after vector erase, null pointer dereferences
  (unchecked dynamic_cast, find, return values), uncaught exceptions
  in destructors (std::terminate risk), uninitialized members,
  unsigned integer underflow, printf format mismatches, missing
  break in switch, non-array delete, copy-paste errors, use-after-free
  in stack operations, double-scaled pointer arithmetic in UTF-16,
  and resource leaks.
- Fix recurrence frequency not saving in calendar event repeat dialog.
  The frequency popup (Daily/Weekly/Monthly/Yearly) was read from the
  wrong control (the end-condition radio group instead of the frequency
  dropdown), so the saved frequency was always wrong. Copy-paste bug
  in Linux platform code; Mac and Win32 were correct.
- Fix calendar event cross mark constant (copy-paste: same bytes as
  tick mark). Wire up cross mark prefix for cancelled events.
- Change default recurrence frequency from Yearly to Daily (all
  platforms), matching Google Calendar, Outlook, and Thunderbird.
- Add check mark, heavy check mark, ballot X, and heavy ballot X to
  typographic substitution table for calendar status display.
- Fix mojibake in messages containing a UTF-8 byte-order mark (BOM).
  Several mail clients (notably Outlook and iOS Mail) embed BOMs in
  their messages, which caused Mulberry's UTF-16 converter to flip
  byte order, garbling all subsequent characters. A BOM at the start
  of a message garbled the entire message; a BOM mid-stream (common
  in quoted reply text) garbled everything after it.
- Fix format=flowed delsp buffer boundary bug. When a trailing space
  for delsp fell exactly on an 8KB filter buffer boundary, it was not
  removed, producing extra spaces in the displayed text. Documented by
  original author as a known bug (`FIXME` comment) but never fixed.
- Fix spurious blank lines in messages from the Microsoft mail stack
  (Outlook, Exchange). These products QP-encode bare carriage returns
  in message bodies, which were rendered as extra blank lines instead
  of being normalized per RFC 5322 section 4.
- Fix preferences corruption and offline mail cache corruption on
  64-bit systems. Several on-disk data structures used `unsigned long`
  (8 bytes on LP64, 4 bytes on ILP32) for fields that are serialized
  as 4 bytes, causing silent data corruption. In the case of
  preferences, a corrupted version stamp triggered an infinite rewrite
  loop causing 100% CPU and eventual out-of-memory crash.
- Fix "Undisclosed recipients:;" appearing as a reply target when
  replying to messages with empty group addresses.
- Fix 12-hour time display despite 24-hour locale setting (e.g.
  `LC_TIME=nb_NO.UTF-8`), and wrong day/month order for some locales.
  The locale time and date formats are now inspected for 12-hour and
  day/month conversions instead of guessing from the first character
  of formatted output, which broke on formats such as `kl. %H.%M`.
- Fix auto-save drafts interval checkbox being non-functional
  (duplicated condition checked wrong control).
- Replace deprecated 3DES with AES-128-CBC for S/MIME encryption.
  3DES was withdrawn by NIST in 2023 and is vulnerable to Sweet32
  attacks on large messages. AES-128-CBC is the current standard
  across modern S/MIME implementations.
- Modernize internal keyring encryption from MD5+RC4 to Argon2id
  key derivation and XChaCha20-Poly1305 authenticated encryption
  via libsodium. Fix keyring file permissions to 0600.
- Replace MD5 hashing in Message-ID and MIME boundary generation
  with libsodium random bytes. Provides better entropy and
  eliminates platform-specific random number generation.
- Replace SHA-1 with SHA-256 for X.509 certificate fingerprints.
  Client certificates chosen in existing accounts and certificates
  accepted for good are still recognised.
- Replace 3DES with AES-256-CBC for private key file encryption.
- Fix HTML attribute values with non-ASCII characters being
  truncated. Quoted attribute values (alt text, URLs, etc.)
  containing characters outside US-ASCII were cut off at the
  first non-ASCII character.
- Fix empty HTML attribute values (`=""`) causing subsequent
  attributes to be consumed as part of the value.
- Fix use-after-free in JX string insert and replace operations
  when the source data pointed into the string being modified.
- Fix a memory leak on every regular expression match in JX, used
  by font lists, file name filters and text search.
- Fix missing comma concatenating adjacent string literals in match
  descriptors, memory leaks on realloc failure, and uninitialized
  variables in HTTP content handling and window setup.
- Fix calendar import with Merge emptying the calendar. Merging an
  .ics file synchronised the calendar with the file, which removed
  every item not in the file from the local copy of a CalDAV calendar
  (where it stayed missing) and from WebDAV and local calendars
  themselves. Merge now adds only the file's new events and tasks and
  never changes or removes existing items; it is available for
  connected CalDAV calendars and local calendars. Recurring events
  with changed instances are not merged yet.
- Fix a CalDAV item whose upload failed keeping a server name it did
  not own, so that a later change or removal could overwrite or delete
  another item stored under that name. Changing an item that was never
  uploaded no longer sends it to the calendar's own address.
- On Linux, a window whose saved position is off the screen (for
  example after moving from a larger monitor) opens at the nearest
  edge, as on Mac and Windows, instead of wrapped round to another
  part of the screen.
- Fix crashes on Linux when adding a trigger to a rule, when opening
  the properties of a draft part in a charset such as UTF-8, and when
  pressing Return on a day in the calendar's month view.
- On Linux, the rule trigger and alert preferences list the built-in
  cabinets by name, and the draft part properties offer "Automatic"
  and show the right charset; every choice was off by one. On Linux
  and Mac, an existing trigger shows its own account instead of the
  one before it.
- Fix the attachment alert appearing, and messages being marked as
  read, for a message in the Email tab while another tab is shown.
- On Linux, show the icons in the account lists of the preferences and
  in the toolbar's Add Button menu.
- On Linux, icons in lists no longer have a pale or coloured edge on
  coloured or selected rows.
- On Linux, show the arrows of the time and number fields, which were
  drawn as question marks.
- On Linux, Help Topics shows the help text instead of an error, and
  its web and mail links work.
- On Linux, Home selects the first row of a list.
- On Linux, the macro, caption and header/footer editors use the
  preferred tab width, and Tab types a tab there.
- Shortened text always ends in three dots. On Linux they were missing
  when the cut fell inside a letter such as ø, and on Windows one of
  the three was lost.
- In messages with broken UTF-8, each broken character shows as a
  question mark; the letters and line breaks after it are no longer
  lost.
- Mulberry starts even if a saved search, a rule or a list in the
  preferences is damaged. A damaged search or rule matches no
  messages.
- Fix searches for text in local mailboxes missing some messages,
  mostly longer ones and ones that had not been opened yet.
- Fix replies to messages with emoji: the quoted text and the subject
  showed odd characters in place of the emoji, and could lose
  everything after it.
- Fix emoji in messages sent with styled text, or with the setting for
  always using Unicode off. They arrived broken or were lost.
- Fix messages and subjects in UTF-16 being unreadable, and text
  attachments in UTF-16 being damaged when saved.
- Fix characters given by number in HTML messages. Hexadecimal numbers
  with a letter in them, such as `&#xE9;` (é), became a space or another
  character, and emoji became a different character.
- Fix emoji in the names of IMAP folders. New folders got a different
  character in place of the emoji, and folders made by other programs
  showed two odd characters.
- Fix IMAP folder names that a server sends without encoding them, such
  as a plain `R&D`, showing random characters. They are now shown as the
  server sends them.
- On Linux, Find selects the text it found instead of something else.
- Fix Find on Linux and macOS finding text at the very end that isn't
  the same, and "Entire Word" matching a word there with one more
  letter.
- Fix Replace All never finishing with Wrap or Backwards on when the new
  text contains the old one, such as `cat` and `my cat`. On Windows and
  macOS it could also stop too early.
- On Linux, links and attachments open correctly when the link or file
  name has spaces, quotes or semicolons in it. A link could also add
  options to the command that starts the browser.
- On Linux, the external editor setting "%s" uses `$EDITOR`.
- When an administrator locks out calendars, pressing 6 in the main
  window no longer crashes. On Linux, the locks for calendars and remote
  preferences disable the right types in the new account dialog.
- On Linux, fix a crash when logging in with a configuration plug-in.
- On Linux, emoji can be pasted, copied and edited in drafts. Pasting
  text with an emoji lost everything after it, and Backspace removed
  only half of it.
- On Linux, undoing the deletion of a letter such as ø or € brings the
  letter back instead of a box.
- On Linux, letters such as ø and € in window titles are no longer
  garbled.
- Fix events losing their repeat rule on Linux. Changing anything in an
  event with an advanced or complex rule, such as every Tuesday and
  Thursday, made it repeat every day without end.
- Fix a crash on events that have exceptions but no repeat rule.
- Fix changes made to mail while offline on Linux. Flags, copies,
  deleted messages, and new, renamed, deleted or unsubscribed mailboxes
  were not sent to the server when going online again.
- Fix local mailboxes, and mailboxes synchronised for offline use, that
  could not be opened on 64-bit systems if a message had another message
  attached. Going offline with one ended Mulberry.
- Show the right time zone for messages from west of UTC in these
  mailboxes on 64-bit systems.
- Synchronise the mailboxes added when going offline, also when the
  AutoSync cabinet is empty.
- Fix a crash when viewing damaged text/enriched messages.
- Warn when an attachment could not be saved completely, for example
  because the disk is full. On Linux it was cut off without a warning.
- Use the passphrase typed into Mulberry with GnuPG 2.1 and later.
  GnuPG asked for it again in a window of its own, or failed. Signing
  and decrypting now need GnuPG 2.1 or later.
- Fix a buffer overflow when a message with a very long encoded subject
  or name was listed or opened.
- On Linux, fix a crash when a click, such as OK in the dialog for
  disconnecting, came just as the server was sending something.
- Fix invitations and replies in calendars: an updated invitation keeps
  its alarms, cancelling one occurrence no longer affects the others,
  and the chosen answer is saved with the event.
- Fix changes to calendars and contacts made while offline being lost,
  sent twice or overwritten by older ones. Contacts deleted offline
  were never deleted on the server. A change that the server refuses
  for the moment is kept and sent again at the next check. Contacts
  are sent as soon as Mulberry is connected, like calendars. If the
  connection is lost while they are sent, an alert says so.
- Fix changing or deleting single occurrences of repeating events on
  CalDAV servers, and "Change All" moving the start of a series.
- Fix repeating events on days that a month or year does not have, week
  numbers, and time zones around the change to summer time.
- Importing a file that is not a calendar with "Replace" no longer
  empties the calendar. Calendars on a CalDAV server no longer offer
  "Replace", which removed their events one by one.
- Fix calendars and address books not being created in a folder on a
  CalDAV or CardDAV server.
- If mail was changed offline and never sent to the server, Mulberry
  asks about it at the next start.
- On Linux, text typed after a draft was saved by hand now counts as a
  change, so that the window asks before it is closed.
- On Windows and macOS, the window of a draft stays open if the draft
  could not be saved in a mailbox.
- On Linux, keys typed while Mulberry checks for mail are no longer
  lost.
- The reply window closes if its message has been deleted elsewhere.
- On Linux, plug-ins are no longer loaded from the current folder.
- Encrypted OpenPGP messages with an expired signature can be read.
- Fix access rights: "Apply to All Selected" could remove all rights,
  and on Linux and macOS "Read-only" for a calendar could allow changes.
  Calendars now have their own list of styles for access rights. On
  Linux, the button for the right to schedule can be seen.
- Fix damaged calendar files and vCards making Mulberry hang, and events
  after the damaged part being lost.
- Changes to mail made offline no longer affect newer messages. If a
  message that was only saved offline was deleted, all newer ones could
  be deleted too.
- One refused message no longer holds up the rest of the mail queue.
- Mail that is still in the queue when Mulberry starts is sent at once,
  except messages on hold. It used to wait until another message was
  sent. The same applies after OK in the preferences.
- Fix the missing question before disconnecting or quitting while
  messages are on hold in the mail queue.
- Fix rules whose saved search was deleted or is empty. They applied to
  every message.
- Fix Escape, and closing the window, in questions with three buttons on
  Linux. The second button was pressed instead of "Cancel", for example
  when a mailbox was deleted from the favourites or a repeating event
  was deleted.
- Fix the folder of offline copies not being renamed together with its
  account. The copies were downloaded again, and changes that were not
  sent yet were left behind.
- An alert says which calendar could not be read completely if the
  connection is lost.
- Mulberry says that new groups cannot be stored on ACAP and CardDAV
  servers, and that changes made while disconnected may not reach IMSP
  and ACAP servers. They were lost without a word.
- Contacts and groups move to their place in the list when their name is
  changed.
- Synchronising a mailbox takes over labels changed elsewhere.
- On Linux, words that the user has underlined keep their underline if
  the spelling check marks them.
- A wrong passphrase for Mulberry's own keyring no longer leads to the
  other saved passwords being lost.
- A calendar on a WebDAV server that could not be read is no longer
  replaced by an empty one at the next change. CalDAV was not affected.
- A full disk no longer empties local mailboxes and local calendars, the
  preferences, or the recovery copy of a message being written on Linux
  and Windows.
- Fix crashes and buffer overflows when a server sends a damaged or very
  long login challenge (CRAM-MD5, DIGEST-MD5, GSSAPI, Kerberos).
- Fix HTML messages that leave out the end of their head being shown
  empty.
- Fix importing address books from Eudora, Netscape and Quickmail files
  whose lines end as on Linux. Importing vCard and Communicator files no
  longer loses names, phone numbers or group members.
- Fix crashes in Find after the window it searched was closed, and in
  lists after an account was removed. The spelling check no longer
  starts halfway without a dictionary.
- On Linux, fix events, and the place where dragged items are dropped,
  being wrong in windows that are scrolled.
- Characters outside ASCII are kept in styled text.
- On Linux, files with spaces in their names can be dropped on a draft.
- On Linux, the label menus set the label that was chosen.
- On Linux, "Logout" in the "Address" menu logs out.
- On Linux, sorting the members of a group is saved, and sorting them
  twice no longer doubles them.
- If a contact was changed offline and also on the server, both versions
  are kept. The one changed offline is added as a second contact, with
  the day of the change in front of its name, such as "(changed offline
  2026-12-22) Alice Example", and an alert says so. If the contact was
  deleted on the server, the changed one is added there again.
- Invitations are sent by email if the calendar server cannot deliver
  them. An alert names everyone the server did not accept.
- A rule is not carried out if the identity it should send with has been
  deleted, and an alert says so. It used the first identity instead.
- If a rule could not forward, redirect or answer a message, its next
  steps leave that message alone. Before, they could delete it.
- Fix sizes in searches and rules on Linux and Windows. A size in bytes
  was shown as KBytes when the search or rule was opened again.
- On Linux and Windows, busy times from free/busy items are shown in the
  day and week views.
- Favourites get the right name when a folder above them is renamed.
- The command for decoding the text of a message can also decode text
  that starts with `begin-base64`.
- If the new version of a mailbox, calendar, address book or keyring
  file cannot take the place of the old one, the old file is kept and
  the error is shown. A calendar or address book whose file cannot be
  read completely is not opened, so that saving it cannot lose the rest.
- Fix crashes when printing or quoting in a draft without text, closing
  a draft for several messages that could not be set up, opening a
  mailbox file with an impossible date, renaming a mailbox to a name its
  cabinet still held, and starting with damaged settings for an account.
- Fix crashes on very deeply nested HTML, threads and server answers.
- On Windows and macOS, times shown in the local time zone follow the
  summer time (daylight saving time) in force on the date of the
  message. They used the offset of today, and could be an hour wrong.
- On Linux, the date fields in searches and rules only take numbers that
  can be a day, a month or a year.
- On Linux, lists of accounts, address books and calendars can be shown
  in strikethrough, and the settings for keys show the names of the
  arrow and escape keys.

### Removed

- Bundled OpenSSL 0.9.8m library (22MB). Mulberry uses the system
  OpenSSL via dynamic loading; the bundled copy was unused.
- Bundled PCRE 4.5 (from 2004) and GNU regex from the JX toolkit.
  Mulberry now links the system PCRE2 library and glibc regex,
  eliminating multiple Coverity findings in the outdated bundled
  copies.
- Dead `cSTATUS_CHECK` constant (unreferenced; STATUS attributes are
  built dynamically).
- Obsolete `lround()` polyfill that conflicted with modern C library
  headers.
- The "Repeat" tab for tasks. What was chosen there was never saved.

## Prior history

Mulberry was created by Cyrus Daboo and Matt Wall in 1995, originally
for Macintosh, and developed primarily by Daboo ever since. It was
marketed commercially by Cyrusoft International, Inc. (later ISAMET,
Inc.), a company Daboo co-founded. Windows support was added by 2000,
and the first Linux release followed in February 2001 (v2.0.6).
Following ISAMET's Chapter 7 bankruptcy in October 2005, Daboo
acquired the source code rights and made Mulberry available at no
cost in August 2006. The last commercial release was version 4.0.8
(February 2007). In November 2007, he released the full source as
open source under the Apache 2.0 license. Daboo continued development
into the 2010s, working toward a 4.1 release via a Subversion
repository at svn.mulberrymail.com (now offline). Commercial-era
changelogs are preserved in `Build/Bits/`.

In 2009, Martin Dietze ([mbert](https://github.com/mbert/mulberry-main))
ported the Subversion repository to GitHub and maintained the fork
until 2016, cherry-picking patches from Daboo's SVN and achieving
working builds on Linux and macOS.

Several other contributors made notable contributions during the
GitHub era: Kenneth Porter (Win32 builds, fixes, and modernization),
Mike Alexander (GSSAPI Kerberos improvements and build fixes), Lutz
Pogrell (vCard/CalDAV enhancements and GPG signing fix), and Quanah
Gibson-Mount (Visual Studio 2019 support). Their work, and mbert's,
is greatly appreciated and preserved in git history. None of it would
exist without Cyrus Daboo's remarkable two decades of solo development
and his decision to open-source the result.

[4.2a1]: https://github.com/yitzhaq/mulberry-main/releases/tag/v4.2a1
