#include "game/board/com_path.h"
#include "game/board/space.h"
#include "game/flag.h"
#include "game/gamework_data.h"

#include <string.h>

/* v17z98 (Kyle: freeze during a dice roll on Grand Canal): the computer players' path search
 * walks a stretch of the board until a fork or 30 real spaces and notes every space it passes,
 * path points too, in children[32]. Grand Canal has many path points (54 of 125 spaces), so
 * some stretches pass up to 41 spaces: the walk wrote past the array into the next node and
 * the search could then run on forever. Room for 64 now, and the walk ends a stretch there. */
#define PATH_CHILD_MAX 64
#define NODE_INDEX(x) ((x) ? ((x) - pathNodeData) : -1)
/* v17z214 (Kyle: the game froze as a computer player reached the shop on Neon Heights and Enchanted Inferno,
 * music still playing): a branch whose first space already lies on another stretch gets a node with no spaces of
 * its own and one link, back to its own first space (InitPathNode). The searches below then took that node again
 * and again without the length ever growing, and the shop's "go in?" check (DecideComEnter) never returned.
 * Mario Party 4's own boards never make such a branch; Mario Party 7's layouts do. A node's link back to itself is
 * now passed over, each search takes at most PATH_SEARCH_MAX nodes, and the CheckPath walks stop at PATH_DEPTH_MAX. */
#define PATH_SEARCH_MAX 256
#define PATH_DEPTH_MAX 16

typedef struct {
    /* 0x00 */ struct {
        u8 used : 1;
        u8 star : 1;
        u8 pipe : 1;
        u8 shop : 1;
        u8 boo : 1;
        u8 lottery : 1;
    };
    /* 0x01 */ s8 num_links;
    /* 0x02 */ s8 num_children;
    /* 0x03 */ s8 max_len;
    /* 0x04 */ s16 start;
    /* 0x06 */ s16 children[PATH_CHILD_MAX];
    /* 0x46 */ s16 links[BOARD_SPACE_LINKMAX+1];
} PathNode; // Size 0x50 in the original (children[32])

static PathNode *SearchPathNodeSpace(s16 arg0);
static s16 InitPathNode(PathNode *arg0);
static PathNode *FindChildNode(s16 arg0, PathNode *arg1);
static s32 GetNumValidLinks(BoardSpace *arg0, PathNode *arg1);
static void AddValidLinks(BoardSpace *arg0, PathNode *arg1);
static BOOL CheckPathSpace(BoardSpace *arg0);
static s16 FindValidLink(BoardSpace *arg0);
static BOOL CheckEndSpace(BoardSpace *arg0, PathNode *arg1);
static BOOL CheckPath(PathNode *arg0);
static s32 checkPathDepth;
static BOOL CheckPathFlag(PathNode *arg0, u32 arg1);

static PathNode pathNodeData[16];
static PathNode *candidateNodes[16];
static s16 startPathSpaceSearch[16];
static s16 startPathSpace[16];

static s16 numCandidates;
static s16 childNodeCnt;

static PathNode *SearchPathNodeSpace(s16 space) {
    PathNode *node;
    s32 i;

    for (node = pathNodeData, i = 0; i < 16; i++, node++) {
        if (node->start == space) {
            break;
        }
    }
    if (i == 16) {
        node = NULL;
    }
    return node;
}

static s16 InitPathNode(PathNode *node) {
    BoardSpace *space_ptr;
    PathNode *child;
    s32 done;
    s16 i;
    s16 space;
    s16 num_links;
    s16 path_len;
    s16 space_link;

    space_link = node->start;
    done = 0;
    node->num_children = path_len = 0;
    do {
        space = space_link;
        space_ptr = BoardSpaceGet(0, space);
        if (!space_ptr) {
            num_links = 0;
            break;
        }
        node->children[node->num_children] = space;
        child = FindChildNode(space, node);
        if (child) {
            AddValidLinks(space_ptr, node);
            node->num_links = 1;
            node->links[0] = space;
            for (i = 1; i < 5; i++) {
                node->links[i] = 0;
            }
            return 0;
        }
        if (space_ptr->link_cnt == 0) {
            num_links = 0;
            done = 1;
        } else {
            num_links = GetNumValidLinks(space_ptr, node);
            if (num_links == 1) {
                space_link = FindValidLink(space_ptr);
            } else {
                done = 1;
            }
        }
        if (CheckEndSpace(space_ptr, node)) {
            path_len++;
            if (path_len >= node->max_len) {
                num_links = 0;
                done = 1;
            }
        }
        node->num_children++;
        if (node->num_children >= PATH_CHILD_MAX - 1) {
            num_links = 0;
            done = 1;
        }
    } while (done == 0);
    if (space_ptr) {
        AddValidLinks(space_ptr, node);
    }
    node->num_links = num_links;
    return node->max_len - path_len;
}

static PathNode *FindChildNode(s16 arg0, PathNode *arg1) {
    PathNode *node;
    s32 node_idx;
    s32 i;
    s32 j;

    node_idx = NODE_INDEX(arg1);
    if (node_idx == -1) {
        return NULL;
    }
    for (i = 0; i < childNodeCnt; i++) {
        node = &pathNodeData[i];
        if (node != arg1) {
            for (j = 0; j < node->num_children; j++) {
                if (arg0 == node->children[j]) {
                    return node;
                }
            }
        }
    }
    return NULL;
}

static s32 GetNumValidLinks(BoardSpace *space, PathNode *node) {
    BoardSpace *link_space;
    s16 i;
    s16 invalid_links;

    for (invalid_links = i = 0; i < space->link_cnt; i++) {
        link_space = BoardSpaceGet(0, space->link[i]);
        if (!CheckPathSpace(link_space)) {
            invalid_links++;
        }
    }
    if (invalid_links >= space->link_cnt) {
        return 0;
    }
    return space->link_cnt - invalid_links;
}

static void AddValidLinks(BoardSpace *space, PathNode *node) {
    BoardSpace *link_space;
    s16 i;
    s16 link;

    for (link = i = 0; i < space->link_cnt; i++) {
        link_space = BoardSpaceGet(0, space->link[i]);
        if (CheckPathSpace(link_space)) {
            node->links[link] = space->link[i];
            link++;
        }
    }
    for (; link < BOARD_SPACE_LINKMAX+1; link++) {
        node->links[link] = 0;
    }
}

static BOOL CheckPathSpace(BoardSpace *space) {
    if (!space) {
        return FALSE;
    }
    if ((space->flag & 0x02000000) || (space->flag & 0x04000000)) {
        return FALSE;
    } else {
        return TRUE;
    }
}

static s16 FindValidLink(BoardSpace *space) {
    s16 space_link;
    s16 i;
    BoardSpace *space_ptr;

    for (space_link = i = 0; i < space->link_cnt; i++) {
        space_link = space->link[i];
        space_ptr = BoardSpaceGet(0, space_link);
        if (CheckPathSpace(space_ptr)) {
            break;
        }
    }
    return space_link;
}

static BOOL CheckEndSpace(BoardSpace *space, PathNode *node) {
    if (space->flag & 0x80000000) {
    }
    if (space->flag & 0x4000000) {
    }
    if (space->flag & 0x2000000) {
    }
    if (space->flag & 0x180000) {
        node->shop = 1;
    }
    if (space->flag & 0x48000000) {
        node->boo = 1;
    }
    if (space->flag & 0x20000000) {
        node->pipe = 1;
    }
    if (space->flag & 0x10000000) {
        node->lottery = 1;
    }
    switch (space->type) {
        case 8:
            node->star = 1;
            return FALSE;
        case 10:
            return FALSE;
        case 0:
            return FALSE;
    }
    return TRUE;
}

static inline void PushCandidate(PathNode *node) {
    if (numCandidates < 16) {
        candidateNodes[numCandidates] = node;
        numCandidates++;
    }
}

static inline PathNode *PopCandidate(void) {
    PathNode *node;

    numCandidates--;
    if (numCandidates < 0) {
        return NULL;
    } else {
        node = candidateNodes[numCandidates];
        candidateNodes[numCandidates] = NULL;
        return node;
    }
}

static inline PathNode *CreateNode(s16 start, s16 len) {
    PathNode *node;
    s32 i;

    node = pathNodeData;
    for (i = 0; i < 16; i++, node++) {
        if (node->used == 0) {
            break;
        }
    }
    if (i == 16) {
        return NULL;
    } else {
        node->used = 1;
        node->start = start;
        node->max_len = len;
        childNodeCnt++;
        return node;
    }
}

static inline void PopulateCandidates(s16 start, s16 len) {
    PathNode *node;
    s32 num_paths;
    s32 lookahead;
    s32 i;
    PathNode *new_node;

    memset(pathNodeData, 0, sizeof(pathNodeData));
    memset(candidateNodes, 0, sizeof(candidateNodes));
    numCandidates = 0;
    childNodeCnt = 0;
    new_node = CreateNode(start, len);
    PushCandidate(new_node);
    num_paths = 1;
    lookahead = len;
    while (1) {
        if (num_paths <= 0) {
            break;
        }
        node = PopCandidate();
        if (!node) {
            break;
        }
        num_paths--;
        lookahead = InitPathNode(node);
        if (lookahead != 0) {
            if (node->num_links <= 1) {
                break;
            }
            for (i = 0; i < node->num_links; num_paths++, i++) {
                new_node = CreateNode(node->links[i], lookahead);
                if (!new_node) {
                    break;
                }
                PushCandidate(new_node);
            }
        }
    }
}

s16 BoardComPathShortcutLenGet(s16 space, u32 type, s32 block_pipe) {
    s16 len_tbl[10];
    s16 node_tbl[10];
    PathNode *node_link;
    PathNode *node;
    s16 node_idx;
    s16 node_start_idx;
    s16 node_idx_link;
    s16 num_nodes;
    s16 len;
    s16 i;
    s32 search_child;
    s32 guard;

    if (_CheckFlag(FLAG_ID_MAKE(1, 11))) {
        return 0;
    }
    PopulateCandidates(space, 30);
    memset(startPathSpaceSearch, 0, sizeof(startPathSpaceSearch));
    memset(len_tbl, 0, sizeof(len_tbl));
    memset(candidateNodes, 0, sizeof(candidateNodes));
    numCandidates = 0;
    node = SearchPathNodeSpace(space);
    node_start_idx = NODE_INDEX(node);
    if (node_start_idx < 0 || node_start_idx >= 16) {
        return 0;
    }
    PushCandidate(node);
    len = 0;
    num_nodes = 0;
    startPathSpaceSearch[node_start_idx] = len;
    search_child = 0;
    guard = 0;
    while (1) {
        node = PopCandidate();
        node_idx = NODE_INDEX(node);
        if (node_idx != -1 && ++guard > PATH_SEARCH_MAX) {
            if (num_nodes != 0) {
                break;
            }
            return 0;
        }
        if (node_idx == -1) {
            if (num_nodes != 0) {
                break;
            }
        } else {
            search_child = 0;
            len = startPathSpaceSearch[node_idx];
            for (i = 0; i < node->num_children; i++) {
                if (block_pipe == 0 && (BoardSpaceFlagGet(0, node->children[i]) & 0x20000000)) {
                    break;
                }
                if (type == BoardSpaceTypeGet(0, node->children[i])) {
                    len_tbl[num_nodes] = len;
                    node_tbl[num_nodes] = node_idx;
                    if (++num_nodes < 10) {
                        search_child = 1;
                        break;
                    } else {
                        goto done;
                    }
                }
                if (len++ >= 30) {
                    search_child = 1;
                    break;
                }
            }
            if (search_child == 0) {
                for (i = 0; i < node->num_links; i++) {
                    node_link = SearchPathNodeSpace(node->links[i]);
                    if (node_link == node) {
                        continue;
                    }
                    node_idx_link = NODE_INDEX(node_link);
                    if (node_idx_link != -1 && node_idx_link >= 0 && node_idx_link < 16) {
                        startPathSpaceSearch[node_idx_link] = len;
                        PushCandidate(node_link);
                    }
                }
            }
            continue;
        }
        return 0;
    }
done:
    len = 10000;
    for (i = 0; i < 10; i++) {
        if (len > len_tbl[i] && len_tbl[i] != 0) {
            len = len_tbl[i];
        }
    }
    return len;
}

/* v17z287 (Kyle: computer players avoid some paths on the Mario Party 7 boards): the search below only asks
 * "does some stretch behind this link reach the Star within 30 spaces?" and takes the first link that says yes,
 * however long the way. Mario Party 4's boards are small loops where that is close enough; on the ported boards
 * (long one-way lanes, many path points, forks that rejoin) it sent the computer the long way round at about a
 * third of the forks it could see the Star from, and saw nothing at all past the 30 spaces. On a ported board the
 * computer now takes the link with the shortest walk to the Star over the whole board, counting dice spaces
 * (path points, type 0 and 10, only break ties). Links into entries, hosts and pipes are left out as before. */
#define PORT_COST_INF 0x7FFFFFFF
#define PORT_COST_STEP 1024
#define PORT_SPACE_MAX 256
static s32 portCost[PORT_SPACE_MAX + 1];

static s32 PortStepCost(BoardSpace *space) {
    return (space->type == 0 || space->type == 10) ? 1 : PORT_COST_STEP;
}

static s16 PortPathBestGet(s16 start) {
    BoardSpace *space;
    BoardSpace *link;
    s32 count;
    s32 changed;
    s32 pass;
    s32 cost;
    s32 best_cost;
    s16 best;
    s32 i;
    s32 j;

    count = BoardSpaceCountGet(0);
    if (count > PORT_SPACE_MAX) {
        count = PORT_SPACE_MAX;
    }
    space = BoardSpaceGet(0, start);
    if (space == NULL || space->type == 8) {
        return -1;
    }
    for (i = 1; i <= count; i++) {
        space = BoardSpaceGet(0, i);
        portCost[i] = (space != NULL && space->type == 8) ? 0 : PORT_COST_INF;
    }
    /* cost[u] = the cheapest walk from u to the Star: relax every link until nothing changes */
    for (pass = 0; pass < count; pass++) {
        changed = 0;
        for (i = 1; i <= count; i++) {
            space = BoardSpaceGet(0, i);
            if (space == NULL) {
                continue;
            }
            for (j = 0; j < space->link_cnt && j < BOARD_SPACE_LINKMAX; j++) {
                if (space->link[j] <= 0 || space->link[j] > count || space->link[j] == i) {
                    continue;
                }
                link = BoardSpaceGet(0, space->link[j]);
                if (link == NULL || !CheckPathSpace(link) || portCost[space->link[j]] == PORT_COST_INF) {
                    continue;
                }
                cost = portCost[space->link[j]] + PortStepCost(link);
                if (cost < portCost[i]) {
                    portCost[i] = cost;
                    changed = 1;
                }
            }
        }
        if (!changed) {
            break;
        }
    }
    space = BoardSpaceGet(0, start);
    if (space == NULL) {
        return -1;
    }
    best = -1;
    best_cost = PORT_COST_INF;
    for (j = 0; j < space->link_cnt && j < BOARD_SPACE_LINKMAX; j++) {
        if (space->link[j] <= 0 || space->link[j] > count || space->link[j] == start) {
            continue;
        }
        link = BoardSpaceGet(0, space->link[j]);
        if (link == NULL || !CheckPathSpace(link) || portCost[space->link[j]] == PORT_COST_INF) {
            continue;
        }
        cost = portCost[space->link[j]] + PortStepCost(link);
        if (cost < best_cost) {
            best_cost = cost;
            best = space->link[j];
        }
    }
    return best;
}

s16 BoardComPathBestGet(s16 space) {
    PathNode *link_node;
    PathNode *node;
    s32 i;

    if (GWBoardCustomIsPort()) {
        return PortPathBestGet(space);
    }
    PopulateCandidates(space, 30);
    node = SearchPathNodeSpace(space);
    if (!node || node->star != 0) {
        return -1;
    }
    if (node->num_links <= 1) {
        return -1;
    }
    for (i = 0; i < node->num_links; i++) {
        link_node = SearchPathNodeSpace(node->links[i]);
        if (link_node && CheckPath(link_node)) {
            return node->links[i];
        }
    }
    return -1;
}

s16 BoardComPathLenGet(s16 space, s16 space_other) {
    PathNode *node;
    s16 link_node_idx;
    s16 len;
    s16 sp16;
    s16 node_idx;
    s16 node_start_idx;
    s16 i;
    s32 search_child;
    PathNode *link_node;
    s32 guard;

    PopulateCandidates(space, 30);
    memset(startPathSpace, 0, sizeof(startPathSpace));
    memset(candidateNodes, 0, sizeof(candidateNodes));
    numCandidates = 0;
    node = SearchPathNodeSpace(space);
    node_start_idx = NODE_INDEX(node);
    if (node_start_idx < 0 || node_start_idx >= 16) {
        return 0;
    }
    PushCandidate(node);
    len = 0;
    sp16 = 0;
    startPathSpace[node_start_idx] = len;
    search_child = 0;
    guard = 0;
    while (1) {
        node = PopCandidate();
        node_idx = NODE_INDEX(node);
        if (node_idx != -1 && ++guard > PATH_SEARCH_MAX) {
            return 0;
        }
        if (node_idx == -1) {
            if (sp16 != 0) {
                break;
            }
        } else {
            search_child = 0;
            len = startPathSpace[node_idx];
            for (i = 0; i < node->num_children; i++) {
                if (BoardSpaceFlagGet(0, node->children[i]) & 0x20000000) {
                    break;
                }
                if (node->children[i] == space_other) {
                    goto done;
                }
                if (len++ >= 30) {
                    search_child = 1;
                    break;
                }
            }
            if (search_child == 0) {
                for (i = 0; i < node->num_links; i++) {
                    link_node = SearchPathNodeSpace(node->links[i]);
                    if (link_node == node) {
                        continue;
                    }
                    link_node_idx = NODE_INDEX(link_node);
                    if (link_node_idx != -1 && link_node_idx >= 0 && link_node_idx < 16) {
                        startPathSpace[link_node_idx] = len;
                        PushCandidate(link_node);
                    }
                }
            }
            continue;
        }
        return 0;
    }
done:
    return len;
}

static BOOL CheckPath(PathNode *node) {
    s32 i;
    PathNode *link;
    BOOL found;

    if (node->star != 0) {
        return TRUE;
    }
    if (node->num_links <= 1 || checkPathDepth >= PATH_DEPTH_MAX) {
        return FALSE;
    }
    found = FALSE;
    checkPathDepth++;
    for (i = 0; i < node->num_links; i++) {
        link = SearchPathNodeSpace(node->links[i]);
        if (link && link != node && CheckPath(link)) {
            found = TRUE;
            break;
        }
    }
    checkPathDepth--;
    return found;
}

s16 BoardComPathBestGetFlag(s16 space, u32 flag, s16 len) {
    PathNode *node;
    PathNode *node_link;
    s32 i;

    PopulateCandidates(space, len);
    node = SearchPathNodeSpace(space);
    if (!node) {
        return -1;
    }
    if (flag & 0x180000) {
        if (node->star != 0) {
            return -1;
        }
    } else if (flag & 0x08000000) {
        if (node->boo != 0) {
            return -1;
        }
    } else if (flag & 0x10000000) {
        if (node->lottery != 0) {
            return -1;
        }
    }
    if (node->num_links <= 1) {
        return -1;
    }
    for (i = 0; i < node->num_links; i++) {
        node_link = SearchPathNodeSpace(node->links[i]);
        if (node_link && CheckPathFlag(node_link, flag)) {
            return node->links[i];
        }
    }
    return -1;
}

static BOOL CheckPathFlag(PathNode *node, u32 flag) {
    s32 i;
    PathNode *link_node;
    BOOL found;

    if (flag & 0x180000) {
        if (node->star != 0) {
            return TRUE;
        }
    } else if (flag & 0x08000000) {
        if (node->boo != 0) {
            return TRUE;
        }
    } else if (flag & 0x10000000) {
        if (node->lottery != 0) {
            return TRUE;
        }
    }
    if (node->num_links <= 1 || checkPathDepth >= PATH_DEPTH_MAX) {
        return FALSE;
    }
    found = FALSE;
    checkPathDepth++;
    for (i = 0; i < node->num_links; i++) {
        link_node = SearchPathNodeSpace(node->links[i]);
        if (link_node && link_node != node && CheckPathFlag(link_node, flag)) {
            found = TRUE;
            break;
        }
    }
    checkPathDepth--;
    return found;
}
