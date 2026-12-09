/*
 * v0fs makes, checks, and lists a Type 23 drum file or an IBM 1301 disk file holding a PDP-1 Unix file system.
 * Its formats are the 1970 PDP-7 system's, with Unix V1's hierarchy and free map.
 *
 * Usage: v0fs make [-k kernel.dmp] [-n blocks -i iblocks] [-t time] proto image
 *        v0fs check [-p] image
 *        v0fs ls [-b] [-p] image [path]
 *        v0fs cat [-o] [-p] image path
 *        v0fs dsk [-m module] plain module.img
 *        v0fs undsk module.img plain
 *        v0fs mtp plain tape.mtp
 *        v0fs unmtp tape.mtp plain
 * where:
 * make    - build image from the prototype proto, replacing any file of that name
 * -k      - also write the kernel's am1 -T dump, banks 0 to 2, 016 and 017, into fields 31,
 *           30, 28 and 29.
 *           Bank 0 goes in field 31, banks 1 and 2 in field 30 each at its own offset, bank
 *           016 in field 28 and bank 017 in field 29.
 *           Bank 2's words must all lie past bank 1's last, as the boot reads field 30 into
 *           both banks.
 * -n      - make a plain image instead of a drum, a device's file system of blocks blocks,
 *           block b at word 64 x b, with no interleave and no kernel
 * -i      - with -n, its i-node blocks, four i-nodes a block, 4,095 i-nodes at most
 * -t      - with make, the time every i-node is stamped with, as both its creation and its
 *           modification time, in seconds since 00:00, 1 January 2000; the host's local time
 *           now when left out
 * -p      - the image is a plain one, its layout read from its system block
 * check   - walk the directories, the i-nodes and the free map, exit 0 only for a valid image
 * ls      - list the directory path, or the one entry path names, the root when path is left out
 * -b      - with ls, each entry's blocks, with the field and drum address of each
 * cat     - copy the file path to standard output, two characters a word, high half first, as
 *           many as its size in bytes says
 * -o      - with cat, the file's words instead, one octal word a line
 * dsk     - make the IBM 1301 module image module.img, every cylinder formatted six-bit
 *           with twelve 192-character records a track, and copy the plain image
 *           nonzero blocks into it.
 *           Block b is record b mod 12 + 1 of track b / 12, its 64
 *           words three characters a word, the high character first
 * -m      - with dsk, the module number, 0 to 9, 0 by default
 * undsk   - copy the file system on module.img back into a plain image, its layout
 *           from the module's system block.
 *           Free blocks are not read and come back as zeros
 * dsk and undsk run dsk1301 for each record, the one $DSK1301 names, else dsk1301 on PATH.
 * mtp     - make the Microtape image tape.mtp, all 576 blocks, from the plain image
 *           blocks, 2,304 at most, file-system block b is quarter b mod 4 of group b / 4,
 *           group g at tape block 3, (g mod 192) + g / 192, each tape block written as
 *           the kernel writes it forward, -0 its leading checksum, the trailing one making
 *           it total zero
 * unmtp   - copy the file system on tape.mtp back into the plain image plain, its layout from
 *           the tape's system block.
 *           Every tape block the file holds must total zero
 *
 * A path is a list of names separated by '/', looked up from the root, i-number 4, a leading
 * '/' is allowed.
 *
 * The formats are those of the 1970 V0 kernel's sources, s4.s, s5.s, s8.s, the 8-word directory
 * entry and the i-node, in 64-word blocks, with Unix V1's free map in place of the free chain.
 * The system block's free list words describe the map.
 * The i-node is V0's twelve words, then V1's modification and creation times, two words
 * each, high word first, as V0's time, 16 words, four a block.
 * The drum's 250 i-nodes take 63 blocks.
 * Block b is slot b mod 64 of drum field b / 64, the file system taking blocks 0 to 1407 in
 * fields 0 to 21.
 * Fields 22 to 27 are the kernel's swap area, field 28 holds its bank 016, field 29 its bank
 * 017, field 30 its bank 1 and field 31 its bank 0, all outside the file system.
 * Slots are interleaved, slot s lying 64 x ((s x INTERLEAVE) mod 64) words into its field, so
 * consecutive blocks are INTERLEAVE - 1 slots apart on the drum and a reader has time to
 * start the next transfer before its block is reached.
 * The kernel reads the drum with the same mapping, INTERLEAVE must match it.
 *
 * Negative words are ones' complement.
 * A link count of n is stored as -n, 0777777 - n, and a uid of -1 as 0777776.
 *
 * The drum file is the Type 23 drum, 32 fields of 4096 words, each 18-bit word in a
 * little-endian 32-bit word.
 * A shorter file reads as zeros past its end.
 * A plain image is the same words, its blocks consecutive, exactly its file system's
 * length.
 * Its layout is the drum's, scaled, with the system block 0, block 1 unused, the i-node blocks
 * from 2, the free map after them, as many blocks as it needs, then the data.
 * make writes the drum to a temporary file in the image's directory, then renames it,
 * so a failure leaves an existing image as it was.
 *
 * The prototype is the format of the pdp7-unix restoration's build/proto, with V1's x and u,
 * one entry a line, in these forms.
 *     name f[-xu][r-][w-][r-][w-] uid source [inumber]  a file; x executable, u set-uid also
 *     name d[r-][w-][r-][w-] uid [inumber]            a directory, its entries ending at "$"
 *     name i[r-][w-][r-][w-] uid inumber              a special file
 *     name b[r-][w-][r-][w-] uid device [inumber]     a device's special file, V1's
 *     name l---- inumber                              a link, -1 for the entry before it
 * "#" starts a comment, uids are in octal (-1 allowed), i-numbers in decimal.
 * The end of the file ends any directories still open.
 * A file's word can also be five characters, without the x or u, for neither case.
 * The first entry is the top directory, the root, whose name is not stored.
 * Every directory begins with ".", naming itself, and "..", naming its parent, the root
 * naming itself, as V1 does, no directory names the root the old "dd".
 * A file's source is read according to its name's suffix.
 * A .dmp is am1 -T output, taken from address 0 of its bank to its last stored word, or for an
 * executable (x) to its last nonzero word, since exec clears the bank past the file locations.
 * A .oct is octal words separated by white space.
 * Anything else is text packed two characters a word, high half first.
 * A file's size in its i-node is in bytes, two a word, so a .dmp's or .oct's is twice its
 * words, a text's its length, a directory's 16 an entry.
 * A relative source is taken from the prototype's directory.
 * I-numbers 1 to 32 are kept for the fixed files and the terminals, so i-numbers not given are
 * assigned from 33 upward in prototype order.
 * A device's special file is a special i-node with the device's number, 0 to 18, in its first
 * block word.
 * The kernel accesses it after V0's device switch, so its i-number must be 33 or more.
 *
 * The entire drum or plain image, with its layout, is held in one struct image and the parsed
 * prototype in one struct proto, both passed by pointer; blockAddress is the only place a
 * block number becomes an address in the image.
 *
 * Exit status is 0 on success and 1 on any error; check also exits 1 for an invalid image.
 *
 * Revision history:
 *
 * 20-Nov-2026 Claude initial version
 * 24-Nov-2026 Claude "." and ".." naming the parent, the free map, and their checks
 * 25-Nov-2026 Claude plain images for the devices, the b kind, the layout per image
 * 25-Nov-2026 Claude dsk and undsk for 1301 modules, and the kernel's bank 2 in field 30
 * 25-Nov-2026 Claude mtp and unmtp for Microtapes
 * 26-Nov-2026 Claude a large file's indirect blocks among its data, as the kernel lays them
 * 26-Nov-2026 Claude the 16-word i-node with its times, four a block, and -t
 * 26-Nov-2026 Claude the kernel's bank 017 in field 21, the file system in fields 0 to 20
 * 27-Nov-2026 Claude sizes in bytes; the kernel's bank 016 in field 20, the file system in fields 0 to 19
 * 01-Dec-2026 Claude the file system in fields 0 to 21, the kernel's banks 016 and 017 in fields 28 and 29
 * 01-Dec-2026 Claude an executable .dmp without its trailing zeros
 * 07-Dec-2026 Claude comments cleaned for release
 * 07-Dec-2026 Claude the usage's -k line names banks 016 and 017 and fields 28 and 29
 * 07-Dec-2026 Claude function definitions and local declarations laid out to the standard
 * 09-Dec-2026 wje rewrite comments, change some output code
 *
 */
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <getopt.h>
#include <libgen.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>

// The interleave, K, odd so that it permutes a field's 64 slots.
#ifndef INTERLEAVE
#define INTERLEAVE      29          // the fewest the kernel keeps up with on 64-word reads
#endif
#if ((INTERLEAVE % 2) == 0) || (INTERLEAVE < 1)
#error INTERLEAVE must be odd and positive
#endif

#define MASK            0777777
#define FIELDS          32
#define FIELDWORDS      010000
#define DRUMWORDS       (FIELDS * FIELDWORDS)
#define BLOCKWORDS      64
#define SLOTS           (FIELDWORDS / BLOCKWORDS)
#define KERNELFIELD     31                          // the kernel's bank 0
#define KERNEL1FIELD    30                          // and its banks 1 and 2
#define KERNEL3FIELD    29                          // and its bank 017
#define KERNEL3BANK     017
#define KERNEL4FIELD    28                          // and its bank 016
#define KERNEL4BANK     016
#define FSFIELDS        22                          // fields 0 to 21; 22 to 27 the swap area
#define FSBLOCKS        (FSFIELDS * SLOTS)          // blocks 0 to 1407
#define SYSBLOCK        0
#define INODEBLOCK      2
#define INODEBLOCKS     63                          // the drum's, holding DRUMINODES
#define INODESPERBLOCK  4
#define DRUMINODES      250                         // the kernel's NINODE, i-numbers 0 to 249
#define MAPBLOCK        (INODEBLOCK + INODEBLOCKS)  // 65, the free map's first block
#define MAPBITS         18                          // the blocks one map word covers
#define MAPWORDS        ((FSBLOCKS + MAPBITS - 1) / MAPBITS)
#define MAPBLOCKS       2                           // the map's room
#if MAPWORDS > (MAPBLOCKS * BLOCKWORDS)
#error the free map does not fit its blocks
#endif
#define FIRSTDATA       (MAPBLOCK + MAPBLOCKS)      // 67
#if DRUMINODES > (INODEBLOCKS * INODESPERBLOCK)
#error DRUMINODES do not fit in INODEBLOCKS
#endif
#define FIRSTAUTOINUM   33
#define DDINUM          4
#define MAXINODES       07777                       // a dino's i-numbers, 0 to 4,094 used
#define NDEVS           19                          // the kernel's devices, 0 to 18
#define MAXPLAIN        120000                      // a plain image's blocks at most, a 1301 module's
#define DSKRECORDS      12                          // a 1301 track's records, one block each
#define DSKRECORDSTEXT  "12"
#define DSKCHARS        192                         // a record's six-bit characters, 64 words
#define DSKCHARSTEXT    "192"
#define DSKMODULES      10                          // module numbers 0 to 9

// The Microtape's image (Docs/UsingType550Microtape.md, "The image file") is MTPBLOCKS tape
// blocks of MTPWORDS words, the leading checksum, the data words and the trailing checksum,
// each word in a little-endian 32-bit word.
// A tape's file system holds TAPBLOCKS 64-word blocks, a group of four to a tape block.
// The groups are interleaved, MTPIL to one pass of the tape, group g lying at tape block
// MTPIL (g mod MTPPASS) + g / MTPPASS, as the kernel lays them (MTIL in Src/kernel/unix.ah).
// A file's groups in order are so every MTPIL-th block, the time between them the kernel's
// between two groups of a read.
#define MTPBLOCKS       576
#define MTPWORDS        258
#define MTPDATA         256
#define MTPIL           3
#define MTPPASS         (MTPBLOCKS / MTPIL)         // groups a pass, 192
#define MTPGROUP        (MTPDATA / BLOCKWORDS)      // file-system blocks a tape block, 4
#define TAPBLOCKS       (MTPBLOCKS * MTPGROUP)      // a tape's file system's blocks, 2,304

// The system block, 1970's sysdata (s8.s), its free list words describing the free map
// instead.
// The unique number and the time are 1970's.
#define S_MAP           0           // the map's first block
#define S_MAPN          1           // its length in blocks
#define S_IBLK          2           // the first i-node block
#define S_NIBLK         3           // the i-node blocks
#define S_LAST          4           // the file system's last block
#define S_UNIQ          12
#define S_TIM           13

// The i-node (s8.s).
#define INODEWORDS      16
#define I_FLAGS         0
#define I_DSKPS         1
#define NDSKPS          7
#define I_UID           8
#define I_NLKS          9
#define I_SIZE          10
#define I_UNIQ          11
#define I_MTIME         12          // the modification time, two words
#define I_CTIME         14          // the creation time, two words
#define MAXTIME         0777777777777ULL            // 36 bits
#define F_USED          0400000
#define F_LARGE         0200000
#define F_SPECIAL       0000040
#define F_DIRECTORY     0000020
#define F_OWNERREAD     0000010
#define F_OWNERWRITE    0000004
#define F_WORLDREAD     0000002
#define F_WORLDWRITE    0000001
#define F_SETUID        0000200                     // V1's u
#define F_EXEC          0000100                     // V1's x
#define MAXDATABLOCKS   (NDSKPS * BLOCKWORDS)       // a large file's 448 blocks, 28672 words

// The directory entry (s8.s).
#define DIRWORDS        8
#define D_I             0
#define D_NAME          1
#define NAMEWORDS       4
#define NAMECHARS       (NAMEWORDS * 2)
#define D_UNIQ          5

// The kinds of prototype entry.
#define KFILE           0
#define KDIR            1
#define KSPECIAL        2
#define KLINK           3
#define KDEVICE         4

#define LINELEN         1024

// A drum or a plain image, and its file system's layout.
// On the drum the layout is the kernel's defines' (FSBLOCKS and the rest), on a plain image
// what make was told or its system block says.
struct image
{
    bool plain;             // block b at word 64 x b, else the drum's fields and interleave
    uint32_t *wordsP;       // the image's words
    uint32_t nWords;        // DRUMWORDS, or nBlocks x 64
    uint32_t nBlocks;       // the file system's blocks, 0 to nBlocks - 1
    uint32_t inodeBlocks;   // from INODEBLOCK
    int nInodes;            // inodeBlocks x INODESPERBLOCK, at most MAXINODES; the drum's DRUMINODES
    uint32_t mapBlock;      // the free map's first block, after the i-nodes
    uint32_t mapBlocks;     // its blocks
    uint32_t firstData;     // the first data block, after the map
};

struct inode
{
    uint32_t flags;
    uint32_t dskps[NDSKPS];
    uint32_t uid;
    uint32_t nlks;
    uint32_t size;
    uint32_t uniq;
    uint32_t mtime[2];  // high word, then low
    uint32_t ctime[2];
};

// One prototype line; the entries are kept in prototype order, which lists every directory
// before its contents.
struct entry
{
    char name[NAMECHARS + 1];
    int kind;
    uint32_t perms;
    uint32_t uid;
    char *sourceP;
    int inum;           // as given, 0 when not given; for a link, -1 is the entry before
    uint32_t device;    // a device's special file, its device
    int parent;         // index of the directory holding it, -1 for the top
    int line;
    uint32_t *dataP;    // the file's or the directory's words, once read or built
    int size;           // their count
    int bytes;          // a file's size in bytes, the i-node's
};

struct proto
{
    struct entry *entriesP;
    int count;
    int capacity;
    char *dirP;         // the prototype's directory, for relative sources
    char *nameP;
    int nInodes;        // the image's i-nodes, which bound the i-numbers
};

// The address in the image of the first word of file system block `block`, a plain image's
// blocks in order, the drum's interleaved in their fields.
static uint32_t
blockAddress(const struct image *imgP, uint32_t block)
{
uint32_t field;
uint32_t slot;

    if( imgP->plain )
    {
        return (block * BLOCKWORDS);
    }
    field = (block / SLOTS);
    slot = (block % SLOTS);
    return ((field * FIELDWORDS) + (BLOCKWORDS * ((slot * INTERLEAVE) % SLOTS)));
}

// A pointer to the first word of file system block `block`.
static uint32_t *
blockP(struct image *imgP, uint32_t block)
{
    return (&imgP->wordsP[blockAddress(imgP, block)]);
}

// Set the image's layout from its file system's blocks and i-node blocks, the map's room
// following from them, and allocate its words, all zero.
// Returns false, having said why, when the layout does not fit or memory runs out.
static bool
setLayout(struct image *imgP, bool plain, uint32_t nBlocks, uint32_t inodeBlocks)
{
uint32_t mapWords;

    free(imgP->wordsP);
    memset(imgP, 0, sizeof(*imgP));
    imgP->plain = plain;
    imgP->nBlocks = nBlocks;
    imgP->inodeBlocks = inodeBlocks;
    imgP->nInodes = (int)(plain ? (inodeBlocks * INODESPERBLOCK) : DRUMINODES);
    imgP->mapBlock = (INODEBLOCK + inodeBlocks);
    mapWords = ((nBlocks + MAPBITS - 1) / MAPBITS);
    imgP->mapBlocks = ((mapWords + BLOCKWORDS - 1) / BLOCKWORDS);
    imgP->firstData = (imgP->mapBlock + imgP->mapBlocks);
    if( (inodeBlocks < 1) || (imgP->nInodes > MAXINODES) || (nBlocks > MAXPLAIN) ||
        (imgP->firstData >= nBlocks) )
    {
        fprintf(stderr, "v0fs: %u blocks with %u i-node blocks: the layout does not fit; at most %d "
                "i-nodes, %d blocks, and a data block\n", nBlocks, inodeBlocks, MAXINODES, MAXPLAIN);
        return (false);
    }
    imgP->nWords = (plain ? (nBlocks * BLOCKWORDS) : DRUMWORDS);
    if( !(imgP->wordsP = calloc(imgP->nWords, sizeof(uint32_t))) )
    {
        fprintf(stderr, "v0fs: out of memory\n");
        return (false);
    }
    return (true);
}

// -n in ones' complement for n of 0 or more, +0 for 0.
static uint32_t
onesNeg(uint32_t n)
{
    if( n == 0 )
    {
        return (0);
    }
    return ((MASK ^ n) & MASK);
}

// Two characters packed into a word, the first in the high half.
static uint32_t
packChars(int c1, int c2)
{
    return ((((uint32_t)c1 & 0777) << 9) | ((uint32_t)c2 & 0777));
}

// Pack a name of up to eight characters into four words, padded with spaces as the kernel's
// names are.
static void
packName(const char *nameP, uint32_t *wordsP)
{
char padded[NAMECHARS];
int i;
int len;

    len = (int)strlen(nameP);
    for( i = 0; i < NAMECHARS; i++ )
    {
        padded[i] = ((i < len) ? nameP[i] : ' ');
    }
    for( i = 0; i < NAMEWORDS; i++ )
    {
        wordsP[i] = packChars((unsigned char)padded[2 * i], (unsigned char)padded[(2 * i) + 1]);
    }
}

// Unpack a four-word name into a string, trailing spaces and NULs dropped and any other
// unprintable character shown as '?'.
static void
unpackName(const uint32_t *wordsP, char *nameP)
{
int i;
int c;
int end;

    for( i = 0; i < NAMECHARS; i++ )
    {
        c = (int)((i % 2) == 0 ? ((wordsP[i / 2] >> 9) & 0777) : (wordsP[i / 2] & 0777));
        nameP[i] = (((c >= 040) && (c < 0177)) ? (char)c : ((c == 0) ? ' ' : '?'));
    }
    end = NAMECHARS;
    while( (end > 0) && (nameP[end - 1] == ' ') )
    {
        end--;
    }
    nameP[end] = '\0';
}

// Read i-node `inum` from the image.
static void
getInode(struct image *imgP, int inum, struct inode *inodeP)
{
uint32_t *wP;
int i;

    wP = (blockP(imgP, INODEBLOCK + (inum / INODESPERBLOCK)) + (INODEWORDS * (inum % INODESPERBLOCK)));
    inodeP->flags = wP[I_FLAGS];
    for( i = 0; i < NDSKPS; i++ )
    {
        inodeP->dskps[i] = wP[I_DSKPS + i];
    }
    inodeP->uid = wP[I_UID];
    inodeP->nlks = wP[I_NLKS];
    inodeP->size = wP[I_SIZE];
    inodeP->uniq = wP[I_UNIQ];
    for( i = 0; i < 2; i++ )
    {
        inodeP->mtime[i] = wP[I_MTIME + i];
        inodeP->ctime[i] = wP[I_CTIME + i];
    }
}

// Write i-node `inum` into the image.
static void
putInode(struct image *imgP, int inum, const struct inode *inodeP)
{
uint32_t *wP;
int i;

    wP = (blockP(imgP, INODEBLOCK + (inum / INODESPERBLOCK)) + (INODEWORDS * (inum % INODESPERBLOCK)));
    wP[I_FLAGS] = inodeP->flags;
    for( i = 0; i < NDSKPS; i++ )
    {
        wP[I_DSKPS + i] = inodeP->dskps[i];
    }
    wP[I_UID] = inodeP->uid;
    wP[I_NLKS] = inodeP->nlks;
    wP[I_SIZE] = inodeP->size;
    wP[I_UNIQ] = inodeP->uniq;
    for( i = 0; i < 2; i++ )
    {
        wP[I_MTIME + i] = inodeP->mtime[i];
        wP[I_CTIME + i] = inodeP->ctime[i];
    }
}

// The word at addr of an image file, read where it lies.
// Returns false when the file ends before it.
static bool
peekWord(FILE *fP, uint32_t addr, uint32_t *wordP)
{
unsigned char bytes[4];

    if( (fseek(fP, (long)addr * 4, SEEK_SET) != 0) || (fread(bytes, 1, 4, fP) != 4) )
    {
        return (false);
    }
    *wordP = ((uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) | ((uint32_t)bytes[2] << 16) |
              ((uint32_t)bytes[3] << 24));
    return (true);
}

// Set a plain image's layout from its system block's first words, sys[0] to sys[S_LAST].
// Returns false, having said why, when they do not describe a plain image's layout.
static bool
plainLayout(const char *pathP, const uint32_t *sys, struct image *imgP)
{
    if( !setLayout(imgP, true, sys[S_LAST] + 1, sys[S_NIBLK]) )
    {
        return (false);
    }
    if( (sys[S_IBLK] != INODEBLOCK) || (sys[S_MAP] != imgP->mapBlock) || (sys[S_MAPN] != imgP->mapBlocks) )
    {
        fprintf(stderr, "v0fs: %s: the system block's layout is %u %u %u %u %u, not a plain image's\n",
                pathP, sys[S_MAP], sys[S_MAPN], sys[S_IBLK], sys[S_NIBLK], sys[S_LAST]);
        return (false);
    }
    return (true);
}

// Read a drum file into the image, zeros past a short file's end; or, plain, a plain image,
// its layout from its system block, which must describe it and match its length.
// Returns false, having said why, when it cannot be read, holds more than it should, or a
// plain image's system block does not describe it.
static bool
readImage(const char *pathP, bool plain, struct image *imgP)
{
FILE *fP;
unsigned char bytes[4];
size_t got;
uint32_t addr;
uint32_t word;
uint32_t sys[S_LAST + 1];
int i;
long length;

    if( !(fP = fopen(pathP, "rb")) )
    {
        fprintf(stderr, "v0fs: %s: %s\n", pathP, strerror(errno));
        return (false);
    }
    if( !plain )
    {
        if( !setLayout(imgP, false, FSBLOCKS, INODEBLOCKS) )
        {
            fclose(fP);
            return (false);
        }
    }
    else
    {
        for( i = 0; i <= S_LAST; i++ )
        {
            if( !peekWord(fP, (uint32_t)i, &sys[i]) )
            {
                fprintf(stderr, "v0fs: %s: too short for a system block\n", pathP);
                fclose(fP);
                return (false);
            }
        }
        if( !plainLayout(pathP, sys, imgP) )
        {
            fclose(fP);
            return (false);
        }
        if( (fseek(fP, 0, SEEK_END) != 0) || ((length = ftell(fP)) != ((long)imgP->nWords * 4)) )
        {
            fprintf(stderr, "v0fs: %s: not %u words long, as its system block says\n", pathP, imgP->nWords);
            fclose(fP);
            return (false);
        }
        rewind(fP);
    }
    for( addr = 0; addr < imgP->nWords; addr++ )
    {
        got = fread(bytes, 1, 4, fP);
        if( got == 0 )
        {
            break;
        }
        if( got != 4 )
        {
            fprintf(stderr, "v0fs: %s: ends inside a word\n", pathP);
            fclose(fP);
            return (false);
        }
        word = ((uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) | ((uint32_t)bytes[2] << 16) |
                ((uint32_t)bytes[3] << 24));
        if( word > MASK )
        {
            fprintf(stderr, "v0fs: %s: word %06o is %o, more than 18 bits\n", pathP, addr, word);
            fclose(fP);
            return (false);
        }
        imgP->wordsP[addr] = word;
    }
    if( (addr == imgP->nWords) && (fread(bytes, 1, 1, fP) == 1) )
    {
        fprintf(stderr, "v0fs: %s: longer than %u words\n", pathP, imgP->nWords);
        fclose(fP);
        return (false);
    }
    fclose(fP);
    return (true);
}

// Write the whole image to a temporary file beside pathP, then rename it over pathP.
// Returns false, having said why, on any failure, leaving pathP as it was.
static bool
writeImage(const char *pathP, const struct image *imgP)
{
char *tmpP;
char *copyP;
int fd;
FILE *fP;
uint32_t addr;
unsigned char bytes[4];
bool ok;

    copyP = strdup(pathP);
    tmpP = malloc(strlen(pathP) + 32);
    if( !copyP || !tmpP )
    {
        fprintf(stderr, "v0fs: out of memory\n");
        free(copyP);
        free(tmpP);
        return (false);
    }
    sprintf(tmpP, "%s/.v0fs.XXXXXX", dirname(copyP));
    free(copyP);
    if( (fd = mkstemp(tmpP)) < 0 )
    {
        fprintf(stderr, "v0fs: %s: %s\n", tmpP, strerror(errno));
        free(tmpP);
        return (false);
    }
    if( !(fP = fdopen(fd, "wb")) )
    {
        fprintf(stderr, "v0fs: %s: %s\n", tmpP, strerror(errno));
        close(fd);
        unlink(tmpP);
        free(tmpP);
        return (false);
    }
    ok = true;
    for( addr = 0; (addr < imgP->nWords) && ok; addr++ )
    {
        bytes[0] = (unsigned char)(imgP->wordsP[addr] & 0377);
        bytes[1] = (unsigned char)((imgP->wordsP[addr] >> 8) & 0377);
        bytes[2] = (unsigned char)((imgP->wordsP[addr] >> 16) & 0377);
        bytes[3] = 0;
        ok = (fwrite(bytes, 1, 4, fP) == 4);
    }
    if( (fclose(fP) != 0) || !ok )
    {
        fprintf(stderr, "v0fs: %s: write failed\n", tmpP);
        unlink(tmpP);
        free(tmpP);
        return (false);
    }
    if( rename(tmpP, pathP) != 0 )
    {
        fprintf(stderr, "v0fs: %s: %s\n", pathP, strerror(errno));
        unlink(tmpP);
        free(tmpP);
        return (false);
    }
    free(tmpP);
    return (true);
}

// Append a word to a growing array, doubling it as needed.
// Returns false when memory runs out.
static bool
pushWord(uint32_t **wordsPP, int *countP, int *capP, uint32_t word)
{
uint32_t *newP;

    if( *countP == *capP )
    {
        *capP = ((*capP == 0) ? 256 : (*capP * 2));
        if( !(newP = realloc(*wordsPP, (size_t)*capP * sizeof(uint32_t))) )
        {
            fprintf(stderr, "v0fs: out of memory\n");
            return (false);
        }
        *wordsPP = newP;
    }
    (*wordsPP)[(*countP)++] = word;
    return (true);
}

// Read am1 -T output, "address value" lines, the last one the start address, not a word.
// The words must all lie in one bank, and *wordsPP gets the bank's words from its address 0 to
// its last stored word; or, for the kernel, in banks 0 to 2, 016 and 017, and *wordsPP gets the
// words from 0:0 to the last stored, each at its 16-bit address, with *storedPP marking each
// word the dump stored (the kernel's only; NULL otherwise).
// Returns false, having said why, on a malformed file or a word outside the allowed banks.
static bool
readDump(const char *pathP, bool kernel, uint32_t **wordsPP, int *countP,
         unsigned char **storedPP)
{
FILE *fP;
char line[LINELEN];
char extra[LINELEN];
unsigned long addr;
unsigned long value;
unsigned long *addrsP;
unsigned long *valuesP;
int n;
int cap;
int i;
int fields;
long bank;
int top;
int index;
unsigned long *growP;

    if( !(fP = fopen(pathP, "r")) )
    {
        fprintf(stderr, "v0fs: %s: %s\n", pathP, strerror(errno));
        return (false);
    }
    addrsP = NULL;
    valuesP = NULL;
    if( storedPP )
    {
        *storedPP = NULL;
    }
    n = 0;
    cap = 0;
    while( fgets(line, sizeof(line), fP) )
    {
        fields = sscanf(line, "%lo %lo %s", &addr, &value, extra);
        if( fields < 1 )
        {
            continue;
        }
        if( fields != 2 )
        {
            fprintf(stderr, "v0fs: %s: not an am1 -T line, or an overlay's word: %s", pathP, line);
            fclose(fP);
            free(addrsP);
            free(valuesP);
            return (false);
        }
        if( n == cap )
        {
            cap = ((cap == 0) ? 1024 : (cap * 2));
            if( !(growP = realloc(addrsP, (size_t)cap * sizeof(unsigned long))) )
            {
                fprintf(stderr, "v0fs: out of memory\n");
                fclose(fP);
                free(addrsP);
                free(valuesP);
                return (false);
            }
            addrsP = growP;
            if( !(growP = realloc(valuesP, (size_t)cap * sizeof(unsigned long))) )
            {
                fprintf(stderr, "v0fs: out of memory\n");
                fclose(fP);
                free(addrsP);
                free(valuesP);
                return (false);
            }
            valuesP = growP;
        }
        addrsP[n] = addr;
        valuesP[n] = value;
        n++;
    }
    fclose(fP);

    // The last line is the start address.
    n--;
    if( n < 1 )
    {
        fprintf(stderr, "v0fs: %s: no words before the start line\n", pathP);
        free(addrsP);
        free(valuesP);
        return (false);
    }
    bank = -1;
    top = -1;
    for( i = 0; i < n; i++ )
    {
        if( (addrsP[i] > 0177777) || (valuesP[i] > MASK) )
        {
            fprintf(stderr, "v0fs: %s: %06lo %06lo is out of range\n", pathP, addrsP[i], valuesP[i]);
            free(addrsP);
            free(valuesP);
            return (false);
        }
        if( kernel )
        {
            if( ((addrsP[i] / FIELDWORDS) > 2) && ((addrsP[i] / FIELDWORDS) != KERNEL3BANK) &&
                ((addrsP[i] / FIELDWORDS) != KERNEL4BANK) )
            {
                fprintf(stderr, "v0fs: %s: word %06lo is outside banks 0 to 2, 016 and 017; the kernel's image is those five\n",
                        pathP, addrsP[i]);
                free(addrsP);
                free(valuesP);
                return (false);
            }
        }
        else if( bank < 0 )
        {
            bank = (long)(addrsP[i] / FIELDWORDS);
        }
        else if( bank != (long)(addrsP[i] / FIELDWORDS) )
        {
            fprintf(stderr, "v0fs: %s: words in banks %lo and %lo; a program is one bank\n",
                    pathP, (unsigned long)bank, addrsP[i] / FIELDWORDS);
            free(addrsP);
            free(valuesP);
            return (false);
        }
        index = (int)(kernel ? addrsP[i] : (addrsP[i] % FIELDWORDS));
        if( index > top )
        {
            top = index;
        }
    }
    if( !(*wordsPP = calloc((size_t)top + 1, sizeof(uint32_t))) ||
        (kernel && !(*storedPP = calloc((size_t)top + 1, 1))) )
    {
        fprintf(stderr, "v0fs: out of memory\n");
        free(*wordsPP);
        free(addrsP);
        free(valuesP);
        return (false);
    }
    for( i = 0; i < n; i++ )
    {
        (*wordsPP)[kernel ? addrsP[i] : (addrsP[i] % FIELDWORDS)] = (uint32_t)valuesP[i];
        if( kernel )
        {
            (*storedPP)[addrsP[i]] = 1;
        }
    }
    *countP = top + 1;
    free(addrsP);
    free(valuesP);
    return (true);
}

// Read a file of octal words separated by white space.
// Returns false, having said why, on anything that is not an 18-bit octal word.
static bool
readOctal(const char *pathP, uint32_t **wordsPP, int *countP)
{
FILE *fP;
char token[64];
char *endP;
unsigned long value;
int cap;

    if( !(fP = fopen(pathP, "r")) )
    {
        fprintf(stderr, "v0fs: %s: %s\n", pathP, strerror(errno));
        return (false);
    }
    *wordsPP = NULL;
    *countP = 0;
    cap = 0;
    while( fscanf(fP, "%63s", token) == 1 )
    {
        errno = 0;
        value = strtoul(token, &endP, 8);
        if( (*endP != '\0') || (errno != 0) || (value > MASK) || (token[0] == '-') )
        {
            fprintf(stderr, "v0fs: %s: %s is not an 18-bit octal word\n", pathP, token);
            fclose(fP);
            return (false);
        }
        if( !pushWord(wordsPP, countP, &cap, (uint32_t)value) )
        {
            fclose(fP);
            return (false);
        }
    }
    fclose(fP);
    return (true);
}

// Read a host text file, two bytes a word, the first in the high half; an odd last byte
// leaves the low half 0.
// *bytesP gets the file's length in bytes, its size in the i-node.
// Returns false, having said why, when it cannot be read.
static bool
readText(const char *pathP, uint32_t **wordsPP, int *countP, int *bytesP)
{
FILE *fP;
int c1;
int c2;
int cap;

    if( !(fP = fopen(pathP, "rb")) )
    {
        fprintf(stderr, "v0fs: %s: %s\n", pathP, strerror(errno));
        return (false);
    }
    *wordsPP = NULL;
    *countP = 0;
    *bytesP = 0;
    cap = 0;
    while( (c1 = getc(fP)) != EOF )
    {
        (*bytesP)++;
        if( (c2 = getc(fP)) == EOF )
        {
            c2 = 0;
        }
        else
        {
            (*bytesP)++;
        }
        if( !pushWord(wordsPP, countP, &cap, packChars(c1, c2)) )
        {
            fclose(fP);
            return (false);
        }
    }
    fclose(fP);
    return (true);
}

// True when nameP ends with suffixP.
static bool
endsWith(const char *nameP, const char *suffixP)
{
size_t n;
size_t s;

    n = strlen(nameP);
    s = strlen(suffixP);
    return ((n >= s) && (strcmp(nameP + (n - s), suffixP) == 0));
}

// Read a file entry's source, by its name's ending, relative to the prototype's directory,
// into its words and its size in bytes, a text file's its length, a binary image's twice its
// words.
// Returns false, having said why, when it cannot be read.
static bool
readSource(struct proto *protoP, struct entry *eP)
{
char *pathP;
bool ok;

    if( eP->sourceP[0] == '/' )
    {
        pathP = strdup(eP->sourceP);
    }
    else
    {
        pathP = malloc(strlen(protoP->dirP) + strlen(eP->sourceP) + 2);
        if( pathP )
        {
            sprintf(pathP, "%s/%s", protoP->dirP, eP->sourceP);
        }
    }
    if( !pathP )
    {
        fprintf(stderr, "v0fs: out of memory\n");
        return (false);
    }
    if( endsWith(pathP, ".dmp") )
    {
        ok = readDump(pathP, false, &eP->dataP, &eP->size, NULL);
        // A command's trailing zeros are left off, since exec and the cold start clear the
        // bank past the file.
        // An overlay file is .oct, read by offset, and kept whole.
        if( ok && (eP->perms & F_EXEC) )
        {
            while( (eP->size > 0) && (eP->dataP[eP->size - 1] == 0) )
            {
                eP->size--;
            }
        }
        eP->bytes = 2 * eP->size;
    }
    else if( endsWith(pathP, ".oct") )
    {
        ok = readOctal(pathP, &eP->dataP, &eP->size);
        eP->bytes = 2 * eP->size;
    }
    else
    {
        ok = readText(pathP, &eP->dataP, &eP->size, &eP->bytes);
    }
    free(pathP);
    return (ok);
}

// Parse a permission word such as drwr- or fxrwr- into its kind and permission bits, the
// word being the kind, then V1's x or u or - when the word is six characters, then the four
// permission bits.
// u, set-uid, is an executable's, so it sets x too.
// Returns false when it is not five or six characters of that form.
static bool
parsePerms(const char *wordP, int *kindP, uint32_t *permsP)
{
const char *bitsP;
uint32_t xu;

    xu = 0;
    if( strlen(wordP) == 6 )
    {
        if( wordP[1] == 'x' )
        {
            xu = F_EXEC;
        }
        else if( wordP[1] == 'u' )
        {
            xu = (F_EXEC | F_SETUID);
        }
        else if( wordP[1] != '-' )
        {
            return (false);
        }
        bitsP = &wordP[2];
    }
    else if( strlen(wordP) == 5 )
    {
        bitsP = &wordP[1];
    }
    else
    {
        return (false);
    }
    switch( wordP[0] )
    {
    case 'f':
        *kindP = KFILE;
        break;
    case 'd':
        *kindP = KDIR;
        break;
    case 'i':
        *kindP = KSPECIAL;
        break;
    case 'b':
        *kindP = KDEVICE;
        break;
    case 'l':
        *kindP = KLINK;
        break;
    default:
        return (false);
    }
    if( (xu != 0) && (*kindP != KFILE) )
    {
        return (false);
    }
    if( ((bitsP[0] != 'r') && (bitsP[0] != '-')) || ((bitsP[1] != 'w') && (bitsP[1] != '-')) ||
        ((bitsP[2] != 'r') && (bitsP[2] != '-')) || ((bitsP[3] != 'w') && (bitsP[3] != '-')) )
    {
        return (false);
    }
    *permsP = (((bitsP[0] == 'r') ? F_OWNERREAD : 0) | ((bitsP[1] == 'w') ? F_OWNERWRITE : 0) |
               ((bitsP[2] == 'r') ? F_WORLDREAD : 0) | ((bitsP[3] == 'w') ? F_WORLDWRITE : 0) | xu);
    return (true);
}

// Parse a uid, -1 or an octal word 0 to 0777777; -1 is stored as ones' complement 0777776.
// The super-user is uid 0; -1 and 777777 are ordinary uids.
// Returns false when it is neither.
static bool
parseUid(const char *wordP, uint32_t *uidP)
{
char *endP;
unsigned long value;

    if( strcmp(wordP, "-1") == 0 )
    {
        *uidP = onesNeg(1);
        return (true);
    }
    errno = 0;
    value = strtoul(wordP, &endP, 8);
    if( (*endP != '\0') || (errno != 0) || (value > 0777777) || (wordP[0] == '-') )
    {
        return (false);
    }
    *uidP = (uint32_t)value;
    return (true);
}

// Parse a decimal i-number below nInodes; -1 is allowed only when allowPrevious.
// Returns false when it is not one.
static bool
parseInum(const char *wordP, bool allowPrevious, int nInodes, int *inumP)
{
char *endP;
long value;

    errno = 0;
    value = strtol(wordP, &endP, 10);
    if( (*endP != '\0') || (errno != 0) )
    {
        return (false);
    }
    if( (value == -1) && allowPrevious )
    {
        *inumP = -1;
        return (true);
    }
    if( (value < 1) || (value >= nInodes) )
    {
        return (false);
    }
    *inumP = (int)value;
    return (true);
}

// Parse a device's number, decimal, 0 to NDEVS - 1.
// Returns false when it is not one.
static bool
parseDevice(const char *wordP, uint32_t *deviceP)
{
char *endP;
long value;

    errno = 0;
    value = strtol(wordP, &endP, 10);
    if( (*endP != '\0') || (errno != 0) || (value < 0) || (value >= NDEVS) )
    {
        return (false);
    }
    *deviceP = (uint32_t)value;
    return (true);
}

// Parse the prototype file into protoP, in order, for an image of nInodes i-nodes.
// Returns false, having said why with the line number, on any malformed line.
static bool
parseProto(const char *pathP, int nInodes, struct proto *protoP)
{
FILE *fP;
char line[LINELEN];
char *words[8];
char *tokP;
char *hashP;
char *copyP;
int nWords;
int lineNo;
int stack[MAXINODES];
int depth;
bool topDone;
struct entry *eP;
struct entry *growP;
int kind;
uint32_t perms;

    memset(protoP, 0, sizeof(*protoP));
    protoP->nInodes = nInodes;
    protoP->nameP = strdup(pathP);
    copyP = strdup(pathP);
    if( !protoP->nameP || !copyP )
    {
        fprintf(stderr, "v0fs: out of memory\n");
        free(copyP);
        return (false);
    }
    protoP->dirP = strdup(dirname(copyP));
    free(copyP);
    if( !(fP = fopen(pathP, "r")) )
    {
        fprintf(stderr, "v0fs: %s: %s\n", pathP, strerror(errno));
        return (false);
    }
    depth = 0;
    topDone = false;
    lineNo = 0;
    while( fgets(line, sizeof(line), fP) )
    {
        lineNo++;
        if( (hashP = strchr(line, '#')) )
        {
            *hashP = '\0';
        }
        nWords = 0;
        for( tokP = strtok(line, " \t\r\n"); tokP && (nWords < 8); tokP = strtok(NULL, " \t\r\n") )
        {
            words[nWords++] = tokP;
        }
        if( nWords == 0 )
        {
            continue;
        }
        if( strcmp(words[0], "$") == 0 )
        {
            if( depth == 0 )
            {
                fprintf(stderr, "v0fs: %s:%d: \"$\" with no directory open\n", pathP, lineNo);
                fclose(fP);
                return (false);
            }
            depth--;
            continue;
        }
        if( topDone && (depth == 0) )
        {
            fprintf(stderr, "v0fs: %s:%d: an entry after the top directory's \"$\"\n", pathP, lineNo);
            fclose(fP);
            return (false);
        }
        if( (nWords < 2) || !parsePerms(words[1], &kind, &perms) )
        {
            fprintf(stderr, "v0fs: %s:%d: expected a name and a permission word such as frwr-\n",
                    pathP, lineNo);
            fclose(fP);
            return (false);
        }
        if( strlen(words[0]) > NAMECHARS )
        {
            fprintf(stderr, "v0fs: %s:%d: %s is longer than %d characters\n", pathP, lineNo,
                    words[0], NAMECHARS);
            fclose(fP);
            return (false);
        }
        if( protoP->count == protoP->capacity )
        {
            protoP->capacity = ((protoP->capacity == 0) ? 64 : (protoP->capacity * 2));
            if( !(growP = realloc(protoP->entriesP, (size_t)protoP->capacity * sizeof(struct entry))) )
            {
                fprintf(stderr, "v0fs: out of memory\n");
                fclose(fP);
                return (false);
            }
            protoP->entriesP = growP;
        }
        eP = &protoP->entriesP[protoP->count];
        memset(eP, 0, sizeof(*eP));
        strcpy(eP->name, words[0]);
        eP->kind = kind;
        eP->perms = perms;
        eP->line = lineNo;
        eP->parent = ((depth == 0) ? -1 : stack[depth - 1]);
        if( (depth == 0) && (kind != KDIR) )
        {
            fprintf(stderr, "v0fs: %s:%d: the first entry must be the top directory\n", pathP, lineNo);
            fclose(fP);
            return (false);
        }

        // The words after the permissions, by kind.
        if( ((kind == KFILE) && ((nWords < 4) || (nWords > 5))) ||
            ((kind == KDIR) && ((nWords < 3) || (nWords > 4))) ||
            ((kind == KSPECIAL) && (nWords != 4)) || ((kind == KLINK) && (nWords != 3)) ||
            ((kind == KDEVICE) && ((nWords < 4) || (nWords > 5))) )
        {
            fprintf(stderr, "v0fs: %s:%d: wrong number of words for this kind of entry\n", pathP, lineNo);
            fclose(fP);
            return (false);
        }
        if( (kind != KLINK) && !parseUid(words[2], &eP->uid) )
        {
            fprintf(stderr, "v0fs: %s:%d: %s is not a uid, -1 or octal\n", pathP, lineNo, words[2]);
            fclose(fP);
            return (false);
        }
        if( ((kind == KFILE) && (nWords == 5) && !parseInum(words[4], false, nInodes, &eP->inum)) ||
            ((kind == KDIR) && (nWords == 4) && !parseInum(words[3], false, nInodes, &eP->inum)) ||
            ((kind == KSPECIAL) && !parseInum(words[3], false, nInodes, &eP->inum)) ||
            ((kind == KLINK) && !parseInum(words[2], true, nInodes, &eP->inum)) ||
            ((kind == KDEVICE) && (nWords == 5) && !parseInum(words[4], false, nInodes, &eP->inum)) )
        {
            fprintf(stderr, "v0fs: %s:%d: bad i-number, 1 to %d\n", pathP, lineNo, nInodes - 1);
            fclose(fP);
            return (false);
        }
        if( (kind == KDEVICE) && (eP->inum != 0) && (eP->inum < FIRSTAUTOINUM) )
        {
            fprintf(stderr, "v0fs: %s:%d: a device's special file is i-number %d or more, past 1970's "
                    "switch\n", pathP, lineNo, FIRSTAUTOINUM);
            fclose(fP);
            return (false);
        }
        if( (kind == KDEVICE) && !parseDevice(words[3], &eP->device) )
        {
            fprintf(stderr, "v0fs: %s:%d: %s is not a device, 0 to %d\n", pathP, lineNo, words[3], NDEVS - 1);
            fclose(fP);
            return (false);
        }
        if( kind == KFILE )
        {
            if( !(eP->sourceP = strdup(words[3])) )
            {
                fprintf(stderr, "v0fs: out of memory\n");
                fclose(fP);
                return (false);
            }
        }
        if( kind == KDIR )
        {
            if( depth == MAXINODES )
            {
                fprintf(stderr, "v0fs: %s:%d: directories nested too deep\n", pathP, lineNo);
                fclose(fP);
                return (false);
            }
            stack[depth++] = protoP->count;
            topDone = true;
        }
        protoP->count++;
    }
    fclose(fP);
    if( protoP->count == 0 )
    {
        fprintf(stderr, "v0fs: %s: no entries\n", pathP);
        return (false);
    }
    // The end of the file ends any directories still open, as the restorers' prototype relies
    // on for its top directory.
    return (true);
}

// Give every entry its i-number, the top directory 4, those given as given, the rest from 33
// upward in prototype order, then each link the i-number it names.
// Returns false, having said why, on a clash, a link to nothing, or no i-numbers left.
static bool
assignInodes(struct proto *protoP)
{
bool taken[MAXINODES];
int i;
int next;
struct entry *eP;

    memset(taken, 0, sizeof(taken));
    eP = &protoP->entriesP[0];
    if( (eP->inum != 0) && (eP->inum != DDINUM) )
    {
        fprintf(stderr, "v0fs: %s:%d: the top directory is dd, i-number %d\n", protoP->nameP,
                eP->line, DDINUM);
        return (false);
    }
    eP->inum = DDINUM;
    for( i = 0; i < protoP->count; i++ )
    {
        eP = &protoP->entriesP[i];
        if( (eP->kind != KLINK) && (eP->inum != 0) )
        {
            if( taken[eP->inum] )
            {
                fprintf(stderr, "v0fs: %s:%d: i-number %d is given twice\n", protoP->nameP, eP->line,
                        eP->inum);
                return (false);
            }
            taken[eP->inum] = true;
        }
    }
    next = FIRSTAUTOINUM;
    for( i = 0; i < protoP->count; i++ )
    {
        eP = &protoP->entriesP[i];
        if( (eP->kind != KLINK) && (eP->inum == 0) )
        {
            while( (next < protoP->nInodes) && taken[next] )
            {
                next++;
            }
            if( next >= protoP->nInodes )
            {
                fprintf(stderr, "v0fs: %s:%d: no i-numbers left, %d in all\n", protoP->nameP, eP->line,
                        protoP->nInodes);
                return (false);
            }
            eP->inum = next;
            taken[next] = true;
        }
    }
    for( i = 0; i < protoP->count; i++ )
    {
        eP = &protoP->entriesP[i];
        if( eP->kind != KLINK )
        {
            continue;
        }
        if( eP->inum == -1 )
        {
            eP->inum = protoP->entriesP[i - 1].inum;
        }
        else if( !taken[eP->inum] )
        {
            fprintf(stderr, "v0fs: %s:%d: link to i-number %d, which no entry has\n", protoP->nameP,
                    eP->line, eP->inum);
            return (false);
        }
    }
    return (true);
}

// Append one directory entry, name naming inum, its unique number inum's.
// Returns false when memory runs out.
static bool
pushEntry(struct entry *dirP, int *capP, const char *nameP, int inum)
{
uint32_t name[NAMEWORDS];

    packName(nameP, name);
    return (pushWord(&dirP->dataP, &dirP->size, capP, (uint32_t)inum) &&
            pushWord(&dirP->dataP, &dirP->size, capP, name[0]) &&
            pushWord(&dirP->dataP, &dirP->size, capP, name[1]) &&
            pushWord(&dirP->dataP, &dirP->size, capP, name[2]) &&
            pushWord(&dirP->dataP, &dirP->size, capP, name[3]) &&
            pushWord(&dirP->dataP, &dirP->size, capP, (uint32_t)inum) &&
            pushWord(&dirP->dataP, &dirP->size, capP, 0) &&
            pushWord(&dirP->dataP, &dirP->size, capP, 0));
}

// Build each directory's words, "." naming the directory, ".." naming its parent (the root's
// naming the root), then its entries in prototype order, as V1's directories are.
// The kernel treats neither name specially; they are entries.
// Returns false when memory runs out.
static bool
buildDirectories(struct proto *protoP)
{
int d;
int i;
int cap;
int parent;
struct entry *dirP;
struct entry *eP;

    for( d = 0; d < protoP->count; d++ )
    {
        dirP = &protoP->entriesP[d];
        if( dirP->kind != KDIR )
        {
            continue;
        }
        dirP->dataP = NULL;
        dirP->size = 0;
        cap = 0;
        parent = ((dirP->parent < 0) ? dirP->inum : protoP->entriesP[dirP->parent].inum);
        if( !pushEntry(dirP, &cap, ".", dirP->inum) || !pushEntry(dirP, &cap, "..", parent) )
        {
            return (false);
        }
        for( i = d + 1; i < protoP->count; i++ )
        {
            eP = &protoP->entriesP[i];
            if( (eP->parent == d) && !pushEntry(dirP, &cap, eP->name, eP->inum) )
            {
                return (false);
            }
        }
    }
    return (true);
}

// Set or clear block b's bit in the free map, in word b / 18 of the map's blocks, bit 0
// (0400000) for the lowest block of the word, so that the kernel's alloc finds the lowest free
// block as the first bit set from the left.
static void
mapBit(struct image *imgP, uint32_t b, bool isFree)
{
uint32_t *wP;
uint32_t bit;

    wP = (blockP(imgP, imgP->mapBlock + ((b / MAPBITS) / BLOCKWORDS)) + ((b / MAPBITS) % BLOCKWORDS));
    bit = (0400000 >> (b % MAPBITS));
    *wP = (isFree ? (*wP | bit) : (*wP & ~bit));
}

// Whether block b's bit is set in the free map.
static bool
mapFree(struct image *imgP, uint32_t b)
{
uint32_t *wP;

    wP = (blockP(imgP, imgP->mapBlock + ((b / MAPBITS) / BLOCKWORDS)) + ((b / MAPBITS) % BLOCKWORDS));
    return ((*wP & (0400000 >> (b % MAPBITS))) != 0);
}

// Lay the file system into the image.
// Blocks are taken in order from the first data block for each file and directory in
// prototype order, a large file's indirect blocks among its data as the kernel lays them.
// Then come the i-nodes, each with a link for every directory entry naming it and both its
// times `stamp`, the free blocks left over set in the free map, and the system block.
// Returns false, having said why, when a file is too large or the drum is full.
static bool
layout(struct proto *protoP, struct image *imgP, uint64_t stamp)
{
int links[MAXINODES];
int highest;
uint32_t next;
uint32_t small[NDSKPS];
uint32_t b;
uint32_t *sysP;
uint32_t *wP;
int i;
int k;
int j;
int nData;
int nInd;
struct entry *eP;
struct inode inode;

    // A link for each entry naming an i-node, a directory's ".", its children's "..", and its
    // entry in its parent, as V1 counted them.
    memset(links, 0, sizeof(links));
    highest = DDINUM;
    for( i = 0; i < protoP->count; i++ )
    {
        eP = &protoP->entriesP[i];
        if( eP->kind == KDIR )
        {
            for( k = 0; (k + DIRWORDS) <= eP->size; k += DIRWORDS )
            {
                links[eP->dataP[k + D_I]]++;
            }
        }
        if( eP->inum > highest )
        {
            highest = eP->inum;
        }
    }

    next = imgP->firstData;
    for( i = 0; i < protoP->count; i++ )
    {
        eP = &protoP->entriesP[i];
        if( eP->kind == KLINK )
        {
            continue;
        }
        memset(&inode, 0, sizeof(inode));
        nData = ((eP->size + BLOCKWORDS - 1) / BLOCKWORDS);
        if( nData > MAXDATABLOCKS )
        {
            fprintf(stderr, "v0fs: %s:%d: %s is %d words, more than the %d a file can hold\n",
                    protoP->nameP, eP->line, eP->name, eP->size, MAXDATABLOCKS * BLOCKWORDS);
            return (false);
        }
        nInd = ((nData > NDSKPS) ? ((nData + BLOCKWORDS - 1) / BLOCKWORDS) : 0);
        if( (next + (uint32_t)nData + (uint32_t)nInd) > imgP->nBlocks )
        {
            fprintf(stderr, "v0fs: %s:%d: the drum is full at %s\n", protoP->nameP, eP->line, eP->name);
            return (false);
        }

        // The data, block by block, in the order the kernel's pget allocates a file it writes
        // into empty space.
        // The first seven blocks are named by the i-node.
        // At the eighth comes a large file's indirect block 0, taking over the seven's numbers,
        // then the eighth; at each 64th after, the next indirect block, then that block.
        // An indirect block so lies just before the first data block it is read for, not past
        // the file's end, which on a Microtape would be a trip there and back for each.
        for( k = 0; k < nData; k++ )
        {
            if( (nInd > 0) && ((k == NDSKPS) || ((k > NDSKPS) && ((k % BLOCKWORDS) == 0))) )
            {
                inode.dskps[k / BLOCKWORDS] = next;
                if( k == NDSKPS )
                {
                    wP = blockP(imgP, next);
                    for( j = 0; j < NDSKPS; j++ )
                    {
                        wP[j] = small[j];
                    }
                }
                next++;
            }
            wP = blockP(imgP, next);
            memcpy(wP, eP->dataP + (k * BLOCKWORDS),
                   (size_t)(((eP->size - (k * BLOCKWORDS)) < BLOCKWORDS) ? (eP->size - (k * BLOCKWORDS)) :
                            BLOCKWORDS) * sizeof(uint32_t));
            if( k < NDSKPS )
            {
                small[k] = next;
            }
            else
            {
                blockP(imgP, inode.dskps[k / BLOCKWORDS])[k % BLOCKWORDS] = next;
            }
            next++;
        }

        // A large file's i-node names its indirect blocks, laid above; a small file's its data.
        if( nInd > 0 )
        {
            inode.flags |= F_LARGE;
        }
        else
        {
            for( k = 0; k < nData; k++ )
            {
                inode.dskps[k] = small[k];
            }
        }
        inode.flags |= (F_USED | eP->perms | ((eP->kind == KDIR) ? F_DIRECTORY : 0) |
                        (((eP->kind == KSPECIAL) || (eP->kind == KDEVICE)) ? F_SPECIAL : 0));
        if( eP->kind == KDEVICE )
        {
            inode.dskps[0] = eP->device;
        }
        inode.uid = eP->uid;
        inode.nlks = onesNeg((uint32_t)links[eP->inum]);
        // The size in bytes, a file's from its source, a directory's two a word, 16 an entry.
        inode.size = (uint32_t)((eP->kind == KFILE) ? eP->bytes : (2 * eP->size));
        inode.uniq = (uint32_t)eP->inum;
        inode.mtime[0] = inode.ctime[0] = (uint32_t)((stamp >> 18) & MASK);
        inode.mtime[1] = inode.ctime[1] = (uint32_t)(stamp & MASK);
        putInode(imgP, eP->inum, &inode);
    }

    // The free blocks, each a bit set in the map; the kernel's alloc takes the lowest first,
    // so the files the system makes go on in ascending order.
    // The map's words past the last block, and the blocks below the data, stay clear.
    for( b = next; b < imgP->nBlocks; b++ )
    {
        mapBit(imgP, b, true);
    }
    sysP = blockP(imgP, SYSBLOCK);
    sysP[S_MAP] = imgP->mapBlock;
    sysP[S_MAPN] = imgP->mapBlocks;
    sysP[S_IBLK] = INODEBLOCK;
    sysP[S_NIBLK] = imgP->inodeBlocks;
    sysP[S_LAST] = (imgP->nBlocks - 1);
    sysP[S_UNIQ] = (uint32_t)highest;
    sysP[S_TIM] = 0;
    sysP[S_TIM + 1] = 0;
    return (true);
}

// The data block holding word `k` * 64 of a file, 0 for a hole.
// Returns false, having said why, when a pointer on the way lies outside the file system.
static bool
dataBlock(struct image *imgP, const struct inode *inodeP, int k, uint32_t *blockOutP)
{
uint32_t ind;

    if( inodeP->flags & F_LARGE )
    {
        if( (k / BLOCKWORDS) >= NDSKPS )
        {
            *blockOutP = 0;
            return (true);
        }
        ind = inodeP->dskps[k / BLOCKWORDS];
        if( ind == 0 )
        {
            *blockOutP = 0;
            return (true);
        }
        if( ind >= imgP->nBlocks )
        {
            fprintf(stderr, "v0fs: indirect block %u is outside the file system\n", ind);
            return (false);
        }
        *blockOutP = blockP(imgP, ind)[k % BLOCKWORDS];
    }
    else
    {
        *blockOutP = ((k < NDSKPS) ? inodeP->dskps[k] : 0);
    }
    if( *blockOutP >= imgP->nBlocks )
    {
        fprintf(stderr, "v0fs: block %u is outside the file system\n", *blockOutP);
        return (false);
    }
    return (true);
}

// The words holding a file's size in bytes, two bytes a word, an odd last one in the high half
// of the last.
static uint32_t
sizeWords(const struct inode *inodeP)
{
    return ((inodeP->size + 1) / 2);
}

// Read a file's words, holes as zeros; *wordsPP is allocated and must be freed.
// Returns false, having said why, on a block outside the file system.
static bool
readFile(struct image *imgP, const struct inode *inodeP, uint32_t **wordsPP)
{
int k;
int nData;
int n;
uint32_t b;
uint32_t words;

    words = sizeWords(inodeP);
    if( !(*wordsPP = calloc((size_t)words + 1, sizeof(uint32_t))) )
    {
        fprintf(stderr, "v0fs: out of memory\n");
        return (false);
    }
    nData = (int)((words + BLOCKWORDS - 1) / BLOCKWORDS);
    for( k = 0; k < nData; k++ )
    {
        if( !dataBlock(imgP, inodeP, k, &b) )
        {
            free(*wordsPP);
            return (false);
        }
        if( b != 0 )
        {
            n = (int)(((words - ((uint32_t)k * BLOCKWORDS)) < BLOCKWORDS) ?
                      (words - ((uint32_t)k * BLOCKWORDS)) : BLOCKWORDS);
            memcpy(*wordsPP + (k * BLOCKWORDS), blockP(imgP, b), (size_t)n * sizeof(uint32_t));
        }
    }
    return (true);
}

// Look a path up from the root; *inumP gets its i-number and nameP its last name, "/" for
// none.
// "." and ".." are entries like any other.
// Returns false, having said why, when a name is missing or a directory is not one.
static bool
lookup(struct image *imgP, const char *pathP, int *inumP, char *nameP)
{
char *copyP;
char *partP;
char *saveP;
char entryName[NAMECHARS + 1];
uint32_t *wordsP;
struct inode inode;
int inum;
int e;
bool found;

    inum = DDINUM;
    strcpy(nameP, "/");
    if( !(copyP = strdup(pathP ? pathP : "")) )
    {
        fprintf(stderr, "v0fs: out of memory\n");
        return (false);
    }
    for( partP = strtok_r(copyP, "/", &saveP); partP; partP = strtok_r(NULL, "/", &saveP) )
    {
        getInode(imgP, inum, &inode);
        if( !(inode.flags & F_USED) || !(inode.flags & F_DIRECTORY) )
        {
            fprintf(stderr, "v0fs: %s: i-node %d is not a directory\n", pathP, inum);
            free(copyP);
            return (false);
        }
        if( !readFile(imgP, &inode, &wordsP) )
        {
            free(copyP);
            return (false);
        }
        found = false;
        for( e = 0; ((e + DIRWORDS) <= (int)sizeWords(&inode)) && !found; e += DIRWORDS )
        {
            unpackName(wordsP + e + D_NAME, entryName);
            if( (wordsP[e + D_I] != 0) && (strcmp(entryName, partP) == 0) )
            {
                inum = (int)wordsP[e + D_I];
                found = true;
            }
        }
        free(wordsP);
        if( !found || (inum >= imgP->nInodes) )
        {
            fprintf(stderr, "v0fs: %s: no entry %s\n", pathP, partP);
            free(copyP);
            return (false);
        }
        snprintf(nameP, NAMECHARS + 1, "%s", partP);
    }
    free(copyP);
    *inumP = inum;
    return (true);
}

// Print one listing line, the i-number, kind and permissions, links, uid, size in bytes and
// name; with showBlocks, a line for each block after it.
static void
listEntry(struct image *imgP, int inum, const char *nameP, bool showBlocks)
{
struct inode inode;
char kind;
char uid[16];
char xu[2];
uint32_t links;
uint32_t b;
int k;
int nData;

    getInode(imgP, inum, &inode);
    if( !(inode.flags & F_USED) )
    {
        printf("%4d free i-node   %s\n", inum, nameP);
        return;
    }
    kind = ((inode.flags & F_DIRECTORY) ? 'd' : ((inode.flags & F_SPECIAL) ?
            ((inum >= FIRSTAUTOINUM) ? 'b' : 'i') : ((inode.flags & F_LARGE) ? 'l' : 's')));
    links = ((inode.nlks == 0) ? 0 : ((inode.nlks & 0400000) ? (MASK - inode.nlks) : inode.nlks));
    if( inode.uid == onesNeg(1) )
    {
        strcpy(uid, "-1");
    }
    else
    {
        snprintf(uid, sizeof(uid), "%o", inode.uid);
    }
    // V1's x or u after the kind only when set, as the prototype writes them.
    xu[0] = ((inode.flags & F_SETUID) ? 'u' : ((inode.flags & F_EXEC) ? 'x' : '\0'));
    xu[1] = '\0';
    printf("%4d %c%s%c%c%c%c %3u %4s %6u %s\n", inum, kind, xu, ((inode.flags & F_OWNERREAD) ? 'r' : '-'),
           ((inode.flags & F_OWNERWRITE) ? 'w' : '-'), ((inode.flags & F_WORLDREAD) ? 'r' : '-'),
           ((inode.flags & F_WORLDWRITE) ? 'w' : '-'), links, uid, inode.size, nameP);
    if( kind == 'b' )
    {
        printf("     device %u\n", inode.dskps[0]);
    }
    if( !showBlocks )
    {
        return;
    }
    nData = (int)((sizeWords(&inode) + BLOCKWORDS - 1) / BLOCKWORDS);
    for( k = 0; k < nData; k++ )
    {
        if( !dataBlock(imgP, &inode, k, &b) )
        {
            return;
        }
        printf("     block %4u field %2u address %04o\n", b, (blockAddress(imgP, b) / FIELDWORDS),
               (blockAddress(imgP, b) % FIELDWORDS));
    }
    if( inode.flags & F_LARGE )
    {
        for( k = 0; k < NDSKPS; k++ )
        {
            if( (b = inode.dskps[k]) != 0 )
            {
                printf("  indirect %4u field %2u address %04o\n", b, (blockAddress(imgP, b) / FIELDWORDS),
                       (blockAddress(imgP, b) % FIELDWORDS));
            }
        }
    }
}

// ls lists a directory's entries, or the one entry the path names.
// Returns the exit status.
static int
commandLs(struct image *imgP, const char *pathP, bool showBlocks)
{
struct inode inode;
uint32_t *wordsP;
char name[NAMECHARS + 1];
int inum;
int e;

    if( !lookup(imgP, pathP, &inum, name) )
    {
        return (1);
    }
    getInode(imgP, inum, &inode);
    if( !(inode.flags & F_USED) || !(inode.flags & F_DIRECTORY) )
    {
        listEntry(imgP, inum, name, showBlocks);
        return (0);
    }
    if( !readFile(imgP, &inode, &wordsP) )
    {
        return (1);
    }
    for( e = 0; (e + DIRWORDS) <= (int)sizeWords(&inode); e += DIRWORDS )
    {
        if( wordsP[e + D_I] == 0 )
        {
            continue;
        }
        unpackName(wordsP + e + D_NAME, name);
        if( wordsP[e + D_I] >= (uint32_t)imgP->nInodes )
        {
            printf("%4u bad i-number %s\n", wordsP[e + D_I], name);
            continue;
        }
        listEntry(imgP, (int)wordsP[e + D_I], name, showBlocks);
    }
    free(wordsP);
    return (0);
}

// cat copies a file's bytes to standard output, as characters, or its words as octal words.
// Returns the exit status.
static int
commandCat(struct image *imgP, const char *pathP, bool octal)
{
struct inode inode;
uint32_t *wordsP;
char name[NAMECHARS + 1];
int inum;
uint32_t i;
uint32_t words;

    if( !lookup(imgP, pathP, &inum, name) )
    {
        return (1);
    }
    getInode(imgP, inum, &inode);
    if( !(inode.flags & F_USED) || (inode.flags & F_SPECIAL) )
    {
        fprintf(stderr, "v0fs: %s: i-node %d is %s\n", pathP, inum,
                ((inode.flags & F_USED) ? "a special file" : "free"));
        return (1);
    }
    if( !readFile(imgP, &inode, &wordsP) )
    {
        return (1);
    }
    words = sizeWords(&inode);
    for( i = 0; i < words; i++ )
    {
        if( octal )
        {
            printf("%06o\n", wordsP[i]);
        }
        else
        {
            // The size says whether the last word's low half is a byte.
            putchar((int)((wordsP[i] >> 9) & 0377));
            if( ((2 * i) + 1) < inode.size )
            {
                putchar((int)(wordsP[i] & 0377));
            }
        }
    }
    free(wordsP);
    return (0);
}

// Record one fault for check.
static void fault(int *faultsP, const char *formatP, ...) __attribute__((format(printf, 2, 3)));
static void
fault(int *faultsP, const char *formatP, ...)
{
va_list args;

    va_start(args, formatP);
    printf("fault: ");
    vprintf(formatP, args);
    printf("\n");
    va_end(args);
    (*faultsP)++;
}

// Mark block b used by i-node inum during check, reporting one outside the data area or
// already used.
static void
markUsed(const struct image *imgP, int *usedBy, uint32_t b, int inum, int *faultsP)
{
    if( (b < imgP->firstData) || (b >= imgP->nBlocks) )
    {
        fault(faultsP, "block %u of i-node %d is outside the data blocks, %u to %u", b, inum, imgP->firstData,
              imgP->nBlocks - 1);
        return;
    }
    if( usedBy[b] != 0 )
    {
        fault(faultsP, "block %u is in two files: i-nodes %d and %d", b, usedBy[b], inum);
        return;
    }
    usedBy[b] = inum;
}

// check checks the system block, the i-nodes' blocks, the free map, the directories from the
// root with their "." and "..", and the link counts.
// Returns the exit status, 0 for a valid image, 1 when any fault is found.
static int
commandCheck(struct image *imgP)
{
int *usedBy;
int refs[MAXINODES];
bool visited[MAXINODES];
int queue[MAXINODES];
int parentOf[MAXINODES];
int head;
int tail;
int faults;
int inum;
int target;
int k;
int e;
int dot;
int dotdot;
int nData;
uint32_t b;
uint32_t *sysP;
uint32_t *wordsP;
uint32_t expected;
char name[NAMECHARS + 1];
struct inode inode;
struct inode targetInode;

    if( !(usedBy = calloc(imgP->nBlocks, sizeof(int))) )
    {
        fprintf(stderr, "v0fs: out of memory\n");
        return (1);
    }
    memset(refs, 0, sizeof(refs));
    memset(visited, 0, sizeof(visited));
    faults = 0;

    // The system block's description of the layout, which the kernel's defines must match on
    // the drum, and which gave a plain image's layout.
    sysP = blockP(imgP, SYSBLOCK);
    if( (sysP[S_MAP] != imgP->mapBlock) || (sysP[S_MAPN] != imgP->mapBlocks) || (sysP[S_IBLK] != INODEBLOCK) ||
        (sysP[S_NIBLK] != imgP->inodeBlocks) || (sysP[S_LAST] != (imgP->nBlocks - 1)) )
    {
        fault(&faults, "the system block's layout is %u %u %u %u %u, not %u %u %d %u %u", sysP[S_MAP],
              sysP[S_MAPN], sysP[S_IBLK], sysP[S_NIBLK], sysP[S_LAST], imgP->mapBlock, imgP->mapBlocks, INODEBLOCK,
              imgP->inodeBlocks, imgP->nBlocks - 1);
    }

    // Every block of every i-node in use; a special file has none, a device's holding its
    // device in its first block word.
    for( inum = 1; inum < imgP->nInodes; inum++ )
    {
        getInode(imgP, inum, &inode);
        if( !(inode.flags & F_USED) || (inode.flags & F_SPECIAL) )
        {
            continue;
        }
        nData = (int)((sizeWords(&inode) + BLOCKWORDS - 1) / BLOCKWORDS);
        for( k = 0; k < NDSKPS; k++ )
        {
            if( (b = inode.dskps[k]) == 0 )
            {
                continue;
            }
            markUsed(imgP, usedBy, b, inum, &faults);
            if( (inode.flags & F_LARGE) && (b >= imgP->firstData) && (b < imgP->nBlocks) )
            {
                for( e = 0; e < BLOCKWORDS; e++ )
                {
                    if( blockP(imgP, b)[e] != 0 )
                    {
                        markUsed(imgP, usedBy, blockP(imgP, b)[e], inum, &faults);
                        if( ((k * BLOCKWORDS) + e) >= nData )
                        {
                            fault(&faults, "i-node %d: block %d is past its size, %u bytes", inum,
                                  (k * BLOCKWORDS) + e, inode.size);
                        }
                    }
                }
            }
            else if( !(inode.flags & F_LARGE) && (k >= nData) )
            {
                fault(&faults, "i-node %d: block %d is past its size, %u bytes", inum, k, inode.size);
            }
        }
    }

    // The free map, each data block used once or free, never both, never neither; nothing
    // below the data free, and every bit past the last block clear.
    for( b = 0; b < imgP->firstData; b++ )
    {
        if( mapFree(imgP, b) )
        {
            fault(&faults, "block %u, below the data blocks, is free in the map", b);
        }
    }
    for( b = imgP->firstData; b < imgP->nBlocks; b++ )
    {
        if( (usedBy[b] != 0) && mapFree(imgP, b) )
        {
            fault(&faults, "block %u is both used, by i-node %d, and free", b, usedBy[b]);
        }
        else if( (usedBy[b] == 0) && !mapFree(imgP, b) )
        {
            fault(&faults, "block %u is lost: neither used nor free", b);
        }
    }
    for( b = imgP->nBlocks; b < (imgP->mapBlocks * BLOCKWORDS * MAPBITS); b++ )
    {
        if( mapFree(imgP, b) )
        {
            fault(&faults, "the free map's bit for block %u, past the last, is set", b);
            break;
        }
    }

    // The directories, from the root, each with "." naming itself and ".." naming the
    // directory it was reached from, the root's naming the root.
    getInode(imgP, DDINUM, &inode);
    if( !(inode.flags & F_USED) || !(inode.flags & F_DIRECTORY) )
    {
        fault(&faults, "the root, i-node %d, is not a directory in use", DDINUM);
    }
    else
    {
        head = 0;
        tail = 0;
        queue[tail++] = DDINUM;
        visited[DDINUM] = true;
        parentOf[DDINUM] = DDINUM;
        while( head < tail )
        {
            inum = queue[head++];
            getInode(imgP, inum, &inode);
            if( !readFile(imgP, &inode, &wordsP) )
            {
                fault(&faults, "directory i-node %d cannot be read", inum);
                continue;
            }
            dot = 0;
            dotdot = 0;
            for( e = 0; (e + DIRWORDS) <= (int)sizeWords(&inode); e += DIRWORDS )
            {
                if( (target = (int)wordsP[e + D_I]) == 0 )
                {
                    continue;
                }
                unpackName(wordsP + e + D_NAME, name);
                if( target >= imgP->nInodes )
                {
                    fault(&faults, "directory i-node %d: entry %s names i-number %d, past %d", inum, name,
                          target, imgP->nInodes - 1);
                    continue;
                }
                getInode(imgP, target, &targetInode);
                if( !(targetInode.flags & F_USED) )
                {
                    fault(&faults, "directory i-node %d: entry %s names free i-node %d", inum, name, target);
                    continue;
                }
                refs[target]++;
                if( strcmp(name, ".") == 0 )
                {
                    dot++;
                    if( target != inum )
                    {
                        fault(&faults, "directory i-node %d: . names i-node %d", inum, target);
                    }
                    continue;
                }
                if( strcmp(name, "..") == 0 )
                {
                    dotdot++;
                    if( target != parentOf[inum] )
                    {
                        fault(&faults, "directory i-node %d: .. names i-node %d, not its parent %d", inum,
                              target, parentOf[inum]);
                    }
                    continue;
                }
                if( (targetInode.flags & F_DIRECTORY) && !visited[target] )
                {
                    visited[target] = true;
                    parentOf[target] = inum;
                    queue[tail++] = target;
                }
            }
            if( (dot != 1) || (dotdot != 1) )
            {
                fault(&faults, "directory i-node %d has %d . entries and %d .. entries, not one each", inum,
                      dot, dotdot);
            }
            free(wordsP);
        }
    }

    // Each i-node in use is named, as often as its link count says.
    for( inum = 1; inum < imgP->nInodes; inum++ )
    {
        getInode(imgP, inum, &inode);
        if( !(inode.flags & F_USED) )
        {
            continue;
        }
        if( refs[inum] == 0 )
        {
            fault(&faults, "i-node %d is in use but no directory names it (orphan)", inum);
            continue;
        }
        expected = onesNeg((uint32_t)refs[inum]);
        if( inode.nlks != expected )
        {
            fault(&faults, "i-node %d has link count %06o, but %d entries name it (%06o)", inum, inode.nlks,
                  refs[inum], expected);
        }
    }

    free(usedBy);
    if( faults == 0 )
    {
        printf("valid\n");
        return (0);
    }
    printf("%d fault%s\n", faults, ((faults == 1) ? "" : "s"));
    return (1);
}

// An IBM 1301 module image, reached only through dsk1301, one record at a time through a
// host file in a scratch directory.
struct module
{
    const char *toolP;      // dsk1301, $DSK1301 else found on PATH
    const char *pathP;      // the module's image file
    char dir[64];           // the scratch directory
    char rec[96];           // its record file
};

// Run dsk1301 with the arguments argsP, NULL ending them, its output left to show.
// Returns false, having said why, when it cannot be run or exits other than 0.
static bool
runTool(struct module *modP, char *const *argsP)
{
pid_t pid;
int status;

    fflush(stdout);
    if( (pid = fork()) < 0 )
    {
        fprintf(stderr, "v0fs: fork: %s\n", strerror(errno));
        return (false);
    }
    if( pid == 0 )
    {
        execvp(modP->toolP, argsP);
        fprintf(stderr, "v0fs: %s: %s\n", modP->toolP, strerror(errno));
        _exit(127);
    }
    if( (waitpid(pid, &status, 0) != pid) || !WIFEXITED(status) || (WEXITSTATUS(status) != 0) )
    {
        fprintf(stderr, "v0fs: %s %s %s failed\n", modP->toolP, argsP[1], modP->pathP);
        return (false);
    }
    return (true);
}

// Set up the module layer for the image file pathP, making its scratch directory.
// Returns false, having said why, when the directory cannot be made.
static bool
moduleOpen(struct module *modP, const char *pathP)
{
const char *tmpP;

    modP->toolP = (getenv("DSK1301") ? getenv("DSK1301") : "dsk1301");
    modP->pathP = pathP;
    tmpP = (getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp");
    if( (strlen(tmpP) + 16) > sizeof(modP->dir) )
    {
        tmpP = "/tmp";
    }
    sprintf(modP->dir, "%s/v0fs.XXXXXX", tmpP);
    if( !mkdtemp(modP->dir) )
    {
        fprintf(stderr, "v0fs: %s: %s\n", modP->dir, strerror(errno));
        return (false);
    }
    sprintf(modP->rec, "%s/rec", modP->dir);
    return (true);
}

// Remove the module layer's scratch directory.
static void
moduleClose(struct module *modP)
{
    unlink(modP->rec);
    rmdir(modP->dir);
}

// Copy block b's 64 words to or from its record, track b / 12, record b mod 12 + 1, its 192
// six-bit characters three a word, the high character first, as the 1301 moves them.
// Returns false, having said why, when dsk1301 or the record file fails.
static bool
moduleBlock(struct module *modP, uint32_t b, uint32_t *wordsP, bool put)
{
unsigned char chars[DSKCHARS];
char track[16];
char record[16];
char *argsP[7];
FILE *fP;
int i;

    sprintf(track, "%04u", (b / DSKRECORDS));
    sprintf(record, "%u", ((b % DSKRECORDS) + 1));
    argsP[0] = (char *)modP->toolP;
    argsP[1] = (put ? "put" : "get");
    argsP[2] = (char *)modP->pathP;
    argsP[3] = track;
    argsP[4] = record;
    argsP[5] = modP->rec;
    argsP[6] = NULL;
    if( put )
    {
        for( i = 0; i < BLOCKWORDS; i++ )
        {
            chars[3 * i] = (unsigned char)((wordsP[i] >> 12) & 077);
            chars[(3 * i) + 1] = (unsigned char)((wordsP[i] >> 6) & 077);
            chars[(3 * i) + 2] = (unsigned char)(wordsP[i] & 077);
        }
        if( !(fP = fopen(modP->rec, "wb")) || (fwrite(chars, 1, DSKCHARS, fP) != DSKCHARS) ||
            (fclose(fP) != 0) )
        {
            fprintf(stderr, "v0fs: %s: write failed\n", modP->rec);
            return (false);
        }
        return (runTool(modP, argsP));
    }
    if( !runTool(modP, argsP) )
    {
        return (false);
    }
    if( !(fP = fopen(modP->rec, "rb")) || (fread(chars, 1, DSKCHARS, fP) != DSKCHARS) )
    {
        fprintf(stderr, "v0fs: %s: track %s record %s is not %d characters\n", modP->pathP, track,
                record, DSKCHARS);
        if( fP )
        {
            fclose(fP);
        }
        return (false);
    }
    fclose(fP);
    for( i = 0; i < BLOCKWORDS; i++ )
    {
        wordsP[i] = ((((uint32_t)chars[3 * i] & 077) << 12) | (((uint32_t)chars[(3 * i) + 1] & 077) << 6) |
                     ((uint32_t)chars[(3 * i) + 2] & 077));
    }
    return (true);
}

// dsk makes the 1301 module image modulePathP, module number moduleNum, formatted as the
// kernel reads it on every cylinder, and copies the plain image's nonzero blocks into it.
// Returns the exit status.
static int
commandDsk(struct image *imgP, const char *modulePathP, int moduleNum)
{
struct module mod;
char number[8];
char *makeP[5];
char *formatP[10];
uint32_t b;
uint32_t *wP;
int i;
bool ok;

    if( access(modulePathP, F_OK) == 0 )
    {
        fprintf(stderr, "v0fs: %s exists; dsk makes a module afresh\n", modulePathP);
        return (1);
    }
    if( !moduleOpen(&mod, modulePathP) )
    {
        return (1);
    }
    sprintf(number, "%d", moduleNum);
    makeP[0] = (char *)mod.toolP;
    makeP[1] = "make";
    makeP[2] = (char *)modulePathP;
    makeP[3] = number;
    makeP[4] = NULL;

    // Every cylinder six-bit, HA2 two characters, record addresses six, DSKRECORDS records of
    // DSKCHARS.
    formatP[0] = (char *)mod.toolP;
    formatP[1] = "format";
    formatP[2] = (char *)modulePathP;
    formatP[3] = "0-249";
    formatP[4] = "6";
    formatP[5] = "2";
    formatP[6] = "6";
    formatP[7] = DSKCHARSTEXT;
    formatP[8] = DSKRECORDSTEXT;
    formatP[9] = NULL;
    ok = (runTool(&mod, makeP) && runTool(&mod, formatP));
    for( b = 0; ok && (b < imgP->nBlocks); b++ )
    {
        wP = blockP(imgP, b);
        for( i = 0; (i < BLOCKWORDS) && (wP[i] == 0); i++ )
        {
        }
        if( i < BLOCKWORDS )
        {
            ok = moduleBlock(&mod, b, wP, true);
        }
    }
    moduleClose(&mod);
    return (ok ? 0 : 1);
}

// undsk copies the file system on the 1301 module image modulePathP into the plain image
// plainPathP, its layout from the module's system block; a block the free map gives as free
// is not read, and comes back as zeros.
// Returns the exit status.
static int
commandUndsk(struct image *imgP, const char *modulePathP, const char *plainPathP)
{
struct module mod;
uint32_t sys[BLOCKWORDS];
uint32_t b;
bool ok;

    if( !moduleOpen(&mod, modulePathP) )
    {
        return (1);
    }
    ok = (moduleBlock(&mod, SYSBLOCK, sys, false) && plainLayout(modulePathP, sys, imgP));
    if( ok )
    {
        memcpy(blockP(imgP, SYSBLOCK), sys, sizeof(sys));
    }
    for( b = 1; ok && (b < imgP->nBlocks); b++ )
    {
        if( (b < imgP->firstData) || !mapFree(imgP, b) )
        {
            ok = moduleBlock(&mod, b, blockP(imgP, b), false);
        }
    }
    moduleClose(&mod);
    return ((ok && writeImage(plainPathP, imgP)) ? 0 : 1);
}

// The tape block holding group g.
static uint32_t
mtpBlock(uint32_t g)
{
    return ((MTPIL * (g % MTPPASS)) + (g / MTPPASS));
}

// a + b as the PDP-1's add makes it, in ones' complement, the carry out added back in, and a
// -0 result made +0.
static uint32_t
onesAdd(uint32_t a, uint32_t b)
{
uint32_t sum;

    sum = (a + b);
    if( sum > MASK )
    {
        sum = ((sum + 1) & MASK);
    }
    return ((sum == MASK) ? 0 : sum);
}

// mtp makes the Microtape image mtpPathP afresh, all MTPBLOCKS blocks, from the plain image's
// blocks, as the kernel writes them forward, -0 the leading checksum, the trailing one the
// complement of the data's sum, so that each block totals zero.
// Blocks past the plain image's are zeros.
// Returns the exit status.
static int
commandMtp(struct image *imgP, const char *mtpPathP)
{
FILE *fP;
uint32_t words[MTPWORDS];
unsigned char bytes[4];
uint32_t tb;
uint32_t g;
uint32_t b;
uint32_t sum;
int k;
bool ok;

    if( imgP->nBlocks > TAPBLOCKS )
    {
        fprintf(stderr, "v0fs: %u blocks, more than a tape's %d\n", imgP->nBlocks, TAPBLOCKS);
        return (1);
    }
    if( access(mtpPathP, F_OK) == 0 )
    {
        fprintf(stderr, "v0fs: %s exists; mtp makes a tape afresh\n", mtpPathP);
        return (1);
    }
    if( !(fP = fopen(mtpPathP, "wb")) )
    {
        fprintf(stderr, "v0fs: %s: %s\n", mtpPathP, strerror(errno));
        return (1);
    }
    ok = true;
    for( tb = 0; ok && (tb < MTPBLOCKS); tb++ )
    {
        g = (((tb % MTPIL) * MTPPASS) + (tb / MTPIL));
        words[0] = MASK;
        sum = 0;
        for( k = 0; k < MTPDATA; k++ )
        {
            b = ((g * MTPGROUP) + (uint32_t)(k / BLOCKWORDS));
            words[1 + k] = ((b < imgP->nBlocks) ? blockP(imgP, b)[k % BLOCKWORDS] : 0);
            sum = onesAdd(sum, words[1 + k]);
        }
        words[MTPWORDS - 1] = ((~sum) & MASK);
        for( k = 0; ok && (k < MTPWORDS); k++ )
        {
            bytes[0] = (unsigned char)(words[k] & 0377);
            bytes[1] = (unsigned char)((words[k] >> 8) & 0377);
            bytes[2] = (unsigned char)((words[k] >> 16) & 0377);
            bytes[3] = 0;
            ok = (fwrite(bytes, 1, 4, fP) == 4);
        }
    }
    if( (fclose(fP) != 0) || !ok )
    {
        fprintf(stderr, "v0fs: %s: write failed\n", mtpPathP);
        unlink(mtpPathP);
        return (1);
    }
    return (0);
}

// unmtp copies the file system on the Microtape image mtpPathP into the plain image
// plainPathP, its layout from the tape's system block.
// Every tape block the file holds must total zero; the blocks past a short file's end are
// blank, zeros.
// Returns the exit status.
static int
commandUnmtp(struct image *imgP, const char *mtpPathP, const char *plainPathP)
{
FILE *fP;
uint32_t *tapeP;
unsigned char bytes[4];
uint32_t nWords;
uint32_t addr;
uint32_t sum;
uint32_t b;
uint32_t *srcP;
size_t got;
bool ok;

    if( !(fP = fopen(mtpPathP, "rb")) )
    {
        fprintf(stderr, "v0fs: %s: %s\n", mtpPathP, strerror(errno));
        return (1);
    }
    if( !(tapeP = calloc(MTPBLOCKS * MTPWORDS, sizeof(uint32_t))) )
    {
        fprintf(stderr, "v0fs: out of memory\n");
        fclose(fP);
        return (1);
    }
    ok = true;
    for( nWords = 0; ok && (nWords < (MTPBLOCKS * MTPWORDS)); nWords++ )
    {
        got = fread(bytes, 1, 4, fP);
        if( got == 0 )
        {
            break;
        }
        tapeP[nWords] = ((uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) | ((uint32_t)bytes[2] << 16) |
                         ((uint32_t)bytes[3] << 24));
        if( (got != 4) || (tapeP[nWords] > MASK) )
        {
            fprintf(stderr, "v0fs: %s: word %o is not an 18-bit word\n", mtpPathP, nWords);
            ok = false;
        }
    }
    if( ok && (((nWords % MTPWORDS) != 0) || (fread(bytes, 1, 1, fP) == 1)) )
    {
        fprintf(stderr, "v0fs: %s: not a tape image, a whole number of blocks up to %d\n", mtpPathP,
                MTPBLOCKS);
        ok = false;
    }
    fclose(fP);
    for( addr = 0; ok && (addr < nWords); addr += MTPWORDS )
    {
        sum = 0;
        for( b = 0; b < MTPWORDS; b++ )
        {
            sum = onesAdd(sum, tapeP[addr + b]);
        }
        if( sum != 0 )
        {
            fprintf(stderr, "v0fs: %s: tape block %o does not total zero\n", mtpPathP, addr / MTPWORDS);
            ok = false;
        }
    }
    srcP = &tapeP[(mtpBlock(0) * MTPWORDS) + 1];
    if( ok )
    {
        ok = plainLayout(mtpPathP, srcP, imgP);
    }
    if( ok && (imgP->nBlocks > TAPBLOCKS) )
    {
        fprintf(stderr, "v0fs: %s: its system block gives %u blocks, more than a tape's %d\n", mtpPathP,
                imgP->nBlocks, TAPBLOCKS);
        ok = false;
    }
    for( b = 0; ok && (b < imgP->nBlocks); b++ )
    {
        srcP = &tapeP[(mtpBlock(b / MTPGROUP) * MTPWORDS) + 1 + ((b % MTPGROUP) * BLOCKWORDS)];
        memcpy(blockP(imgP, b), srcP, BLOCKWORDS * sizeof(uint32_t));
    }
    free(tapeP);
    return ((ok && writeImage(plainPathP, imgP)) ? 0 : 1);
}

// make parses the prototype, reads the sources, lays out the file system and the kernel's
// fields, and writes the image, every i-node's times `stamp`.
// A plain image when nBlocks is not 0, of inodeBlocks i-node blocks.
// Returns the exit status.
static int
commandMake(struct image *imgP, const char *protoNameP, const char *imageNameP,
            const char *kernelNameP, uint32_t nBlocks, uint32_t inodeBlocks,
            uint64_t stamp)
{
struct proto proto;
uint32_t *kernelP;
unsigned char *storedP;
int kernelSize;
int bank1Top;
int field;
int i;

    if( (nBlocks != 0) && kernelNameP )
    {
        fprintf(stderr, "v0fs: a plain image holds no kernel: -k and -n together\n");
        return (1);
    }
    if( ((nBlocks != 0) ? !setLayout(imgP, true, nBlocks, inodeBlocks) :
                          !setLayout(imgP, false, FSBLOCKS, INODEBLOCKS)) )
    {
        return (1);
    }
    if( !parseProto(protoNameP, imgP->nInodes, &proto) || !assignInodes(&proto) )
    {
        return (1);
    }
    for( i = 0; i < proto.count; i++ )
    {
        if( (proto.entriesP[i].kind == KFILE) && !readSource(&proto, &proto.entriesP[i]) )
        {
            return (1);
        }
    }
    if( !buildDirectories(&proto) || !layout(&proto, imgP, stamp) )
    {
        return (1);
    }
    if( kernelNameP )
    {
        if( !readDump(kernelNameP, true, &kernelP, &kernelSize, &storedP) )
        {
            return (1);
        }

        // Bank 2's stored words share field 30 with bank 1's, each at its own offset; the
        // boot reads the field into both banks, so bank 2's must all lie past bank 1's last.
        bank1Top = -1;
        for( i = FIELDWORDS; (i < kernelSize) && (i < (2 * FIELDWORDS)); i++ )
        {
            if( storedP[i] )
            {
                bank1Top = (i % FIELDWORDS);
            }
        }
        for( i = (2 * FIELDWORDS); (i < kernelSize) && (i < (3 * FIELDWORDS)); i++ )
        {
            if( storedP[i] && ((i % FIELDWORDS) <= bank1Top) )
            {
                fprintf(stderr, "v0fs: %s: bank 2's word %06o shares field 30 with bank 1's, which run to 1:%04o\n",
                        kernelNameP, i, bank1Top);
                free(kernelP);
                free(storedP);
                return (1);
            }
        }
        for( i = 0; i < kernelSize; i++ )
        {
            // Bank 0 is written whole, the others' stored words only, since field 30 is shared.
            if( (i < FIELDWORDS) || storedP[i] )
            {
                field = ((i < FIELDWORDS) ? KERNELFIELD :
                         (((i / FIELDWORDS) == KERNEL3BANK) ? KERNEL3FIELD :
                          (((i / FIELDWORDS) == KERNEL4BANK) ? KERNEL4FIELD : KERNEL1FIELD)));
                imgP->wordsP[(field * FIELDWORDS) + (i % FIELDWORDS)] = kernelP[i];
            }
        }
        free(kernelP);
        free(storedP);
    }
    return (writeImage(imageNameP, imgP) ? 0 : 1);
}

// The days from 1 January 2000 to 1 January of `year`, 2000 or later, each a multiple of 4
// and, if of 100, of 400 a leap year, as the kernel counts them (time.ac, tmylen).
static uint64_t
daysBefore(int year)
{
uint64_t days;
int y;

    days = 0;
    for( y = 2000; y < year; y++ )
    {
        days += (((y % 4) == 0) && (((y % 100) != 0) || ((y % 400) == 0))) ? 366 : 365;
    }
    return (days);
}

// The host's local time now as the kernel's calendar time, seconds since 00:00, 1 January
// 2000, the origin of the Chrono-Log clock, which reads the host's local time.
// Returns false, having said why, for a time before 2000 or past 36 bits.
static bool
hostTime(uint64_t *stampP)
{
time_t now;
struct tm *tmP;
uint64_t days;

    now = time(NULL);
    if( !(tmP = localtime(&now)) || (tmP->tm_year < 100) )
    {
        fprintf(stderr, "v0fs: the host's time is not one the kernel keeps: give -t\n");
        return (false);
    }
    days = (daysBefore(tmP->tm_year + 1900) + (uint64_t)tmP->tm_yday);
    *stampP = ((days * 86400) + ((uint64_t)tmP->tm_hour * 3600) + ((uint64_t)tmP->tm_min * 60) +
               (uint64_t)(tmP->tm_sec % 60));
    return (*stampP <= MAXTIME);
}

// Print how to use the program.
static void
usage(void)
{
    fprintf(stderr,
            "usage: v0fs make [-k kernel.dmp] [-n blocks -i iblocks] [-t time] proto image\n"
            "       v0fs check [-p] image\n"
            "       v0fs ls [-b] [-p] image [path]\n"
            "       v0fs cat [-o] [-p] image path\n"
            "       v0fs dsk [-m module] plain module.img\n"
            "       v0fs undsk module.img plain\n"
            "       v0fs mtp plain tape.mtp\n"
            "       v0fs unmtp tape.mtp plain\n"
            "  make: build the drum file image from the prototype proto\n"
            "    -k: write the kernel's am1 -T dump, banks 0 to 2, 016 and 017, into fields 31, 30, 28 and 29, bank 2 past bank 1\n"
            "    -n: a plain image instead, a device's file system of blocks blocks, block b at word 64 b\n"
            "    -i: with -n, its i-node blocks, four i-nodes a block\n"
            "    -t: every i-node's times, seconds since 2000; the host's local time when left out\n"
            "  check: check the file system; exit 0 only when it is valid\n"
            "  ls: list the directory path, or the entry it names; the root when left out\n"
            "    -b: each entry's blocks and their drum addresses\n"
            "  cat: copy the file path to standard output as characters\n"
            "    -o: as octal words, one a line\n"
            "  dsk: make the 1301 module image afresh, formatted, and copy the plain image's blocks into it\n"
            "    -m: the module's number, 0 to 9; 0 when left out\n"
            "  undsk: copy the module's file system back into a plain image, free blocks as zeros\n"
            "  dsk and undsk run $DSK1301, else dsk1301 on PATH\n"
            "  mtp: make the Microtape image afresh from a plain image of 2304 blocks at most\n"
            "  unmtp: copy the tape's file system back into a plain image\n"
            "  -p: the image is a plain one, its layout from its system block\n"
            "  The interleave is %d.\n", INTERLEAVE);
}

// A count given to an option, decimal, 1 or more.
// Returns false when it is not one.
static bool
parseCount(const char *wordP, uint32_t *countP)
{
char *endP;
long value;

    errno = 0;
    value = strtol(wordP, &endP, 10);
    if( (*endP != '\0') || (errno != 0) || (value < 1) || (value > MAXPLAIN) )
    {
        return (false);
    }
    *countP = (uint32_t)value;
    return (true);
}

// Parse the command and its options, and run it.
int
main(int argc, char **argv)
{
static struct image image;
const char *commandP;
const char *kernelNameP;
bool showBlocks;
bool octal;
bool plain;
uint32_t nBlocks;
uint32_t inodeBlocks;
uint32_t moduleNum;
uint64_t stamp;
bool stampGiven;
char *endP;
int opt;
int nArgs;
char **argsP;

    if( argc < 2 )
    {
        usage();
        return (1);
    }
    commandP = argv[1];
    kernelNameP = NULL;
    showBlocks = false;
    octal = false;
    plain = false;
    nBlocks = 0;
    inodeBlocks = 0;
    moduleNum = 0;
    stamp = 0;
    stampGiven = false;

    // getopt sees the command as the program's name.
    optind = 1;
    while( (opt = getopt(argc - 1, argv + 1, "k:n:i:m:t:bop")) != -1 )
    {
        if( (opt == 'k') && (strcmp(commandP, "make") == 0) )
        {
            kernelNameP = optarg;
        }
        else if( ((opt == 'n') || (opt == 'i')) && (strcmp(commandP, "make") == 0) )
        {
            if( !parseCount(optarg, ((opt == 'n') ? &nBlocks : &inodeBlocks)) )
            {
                fprintf(stderr, "v0fs: -%c %s: a count, 1 to %d\n", opt, optarg, MAXPLAIN);
                return (1);
            }
        }
        else if( (opt == 't') && (strcmp(commandP, "make") == 0) )
        {
            errno = 0;
            stamp = strtoull(optarg, &endP, 10);
            if( (*endP != '\0') || (errno != 0) || (optarg[0] == '-') || (stamp > MAXTIME) )
            {
                fprintf(stderr, "v0fs: -t %s: seconds since 2000, in 36 bits\n", optarg);
                return (1);
            }
            stampGiven = true;
        }
        else if( (opt == 'm') && (strcmp(commandP, "dsk") == 0) )
        {
            if( (strcmp(optarg, "0") != 0) && (!parseCount(optarg, &moduleNum) || (moduleNum >= DSKMODULES)) )
            {
                fprintf(stderr, "v0fs: -m %s: a module, 0 to %d\n", optarg, DSKMODULES - 1);
                return (1);
            }
        }
        else if( (opt == 'b') && (strcmp(commandP, "ls") == 0) )
        {
            showBlocks = true;
        }
        else if( (opt == 'o') && (strcmp(commandP, "cat") == 0) )
        {
            octal = true;
        }
        else if( (opt == 'p') && ((strcmp(commandP, "check") == 0) || (strcmp(commandP, "ls") == 0) ||
                                  (strcmp(commandP, "cat") == 0)) )
        {
            plain = true;
        }
        else
        {
            usage();
            return (1);
        }
    }
    argsP = (argv + 1 + optind);
    nArgs = ((argc - 1) - optind);
    if( (nBlocks == 0) != (inodeBlocks == 0) )
    {
        fprintf(stderr, "v0fs: -n and -i go together\n");
        return (1);
    }

    if( (strcmp(commandP, "make") == 0) && (nArgs == 2) )
    {
        if( !stampGiven && !hostTime(&stamp) )
        {
            return (1);
        }
        return (commandMake(&image, argsP[0], argsP[1], kernelNameP, nBlocks, inodeBlocks, stamp));
    }
    if( (strcmp(commandP, "check") == 0) && (nArgs == 1) )
    {
        return (readImage(argsP[0], plain, &image) ? commandCheck(&image) : 1);
    }
    if( (strcmp(commandP, "ls") == 0) && ((nArgs == 1) || (nArgs == 2)) )
    {
        return (readImage(argsP[0], plain, &image) ? commandLs(&image, ((nArgs == 2) ? argsP[1] : NULL), showBlocks) : 1);
    }
    if( (strcmp(commandP, "cat") == 0) && (nArgs == 2) )
    {
        return (readImage(argsP[0], plain, &image) ? commandCat(&image, argsP[1], octal) : 1);
    }
    if( (strcmp(commandP, "dsk") == 0) && (nArgs == 2) )
    {
        return (readImage(argsP[0], true, &image) ? commandDsk(&image, argsP[1], (int)moduleNum) : 1);
    }
    if( (strcmp(commandP, "undsk") == 0) && (nArgs == 2) )
    {
        return (commandUndsk(&image, argsP[0], argsP[1]));
    }
    if( (strcmp(commandP, "mtp") == 0) && (nArgs == 2) )
    {
        return (readImage(argsP[0], true, &image) ? commandMtp(&image, argsP[1]) : 1);
    }
    if( (strcmp(commandP, "unmtp") == 0) && (nArgs == 2) )
    {
        return (commandUnmtp(&image, argsP[0], argsP[1]));
    }
    usage();
    return (1);
}
