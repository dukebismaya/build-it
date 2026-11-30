/*
 * ============================================================
 *     Raft Distributed Consensus (Election & Log Replication)
 * ============================================================
 *
 * Description:
 *   Raft (Diego Ongaro & John Ousterhout, USENIX ATC 2014:
 *   "In Search of an Understandable Consensus Algorithm") is the
 *   replicated state-machine consensus protocol powering etcd
 *   (Kubernetes), CockroachDB, Consul, TiKV, and Kafka KRaft:
 *
 *     1. Leader Election & Term Monotonicity:
 *        Nodes transition Follower -> Candidate -> Leader. A voter
 *        grants its vote in term T at most once, and ONLY if the
 *        candidate's log is at least as up-to-date as the voter's:
 *          `(lastLogTerm_C, lastLogIndex_C) >= (lastLogTerm_V, lastLogIndex_V)`
 *        (Election Safety + Leader Completeness Property).
 *
 *     2. Log Replication & Conflict Truncation (`AppendEntries`):
 *        The leader sends `prevLogIndex` and `prevLogTerm`. If a
 *        follower's log agrees at `prevLogIndex`, it truncates any
 *        conflicting suffix from stale leaders and appends the
 *        leader's new entries.
 *
 *     3. Majority Commit Rule (Figure 8 Safety):
 *        A leader advances `commitIndex` to N iff `matchIndex[i] >= N`
 *        for a strict majority (N_nodes / 2 + 1) AND `log[N].term == currentTerm`.
 *
 * Complexity:
 *   Per-round replication step: O(N_nodes * batch_size)
 * ============================================================
 */

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>

namespace raft_consensus {

    enum class Role { FOLLOWER, CANDIDATE, LEADER };

    struct LogEntry {
        int term;
        std::string command;
    };

    struct Node {
        int id;
        int current_term = 0;
        int voted_for = -1;
        Role role = Role::FOLLOWER;

        std::vector<LogEntry> log{{0, "SENTINEL"}}; // 1-indexed (index 0 is term 0 sentinel)
        int commit_index = 0;
        int last_applied = 0;
        std::vector<std::string> applied_state_machine;

        // Volatile leader state
        std::vector<int> next_index;
        std::vector<int> match_index;

        int last_log_index() const { return static_cast<int>(log.size()) - 1; }
        int last_log_term() const { return log.back().term; }

        void step_down(int new_term) {
            current_term = new_term;
            role = Role::FOLLOWER;
            voted_for = -1;
        }

        void apply_committed() {
            while (last_applied < commit_index) {
                ++last_applied;
                applied_state_machine.push_back(log[last_applied].command);
            }
        }
    };

    class RaftCluster {
        int n_;
        std::vector<Node> nodes_;
        std::vector<std::vector<bool>> reachable_; // network partition matrix

        bool can_talk(int a, int b) const { return reachable_[a][b] && reachable_[b][a]; }
        int majority() const { return n_ / 2 + 1; }

        // RequestVote RPC handler on `voter`
        bool handle_request_vote(Node& voter, int term, int candidate_id,
                                 int last_log_idx, int last_log_term, int& reply_term) {
            if (term > voter.current_term) voter.step_down(term);
            reply_term = voter.current_term;
            if (term < voter.current_term) return false;

            bool log_ok = (last_log_term > voter.last_log_term()) ||
                          (last_log_term == voter.last_log_term() && last_log_idx >= voter.last_log_index());
            if ((voter.voted_for == -1 || voter.voted_for == candidate_id) && log_ok) {
                voter.voted_for = candidate_id;
                return true;
            }
            return false;
        }

        // AppendEntries RPC handler on `follower`
        bool handle_append_entries(Node& follower, int term, int prev_idx, int prev_term,
                                   const std::vector<LogEntry>& entries, int leader_commit,
                                   int& reply_term) {
            if (term > follower.current_term) follower.step_down(term);
            reply_term = follower.current_term;
            if (term < follower.current_term) return false;

            follower.role = Role::FOLLOWER;
            if (prev_idx > follower.last_log_index() || follower.log[prev_idx].term != prev_term)
                return false;

            // Truncate any conflicting entries and append new ones
            int idx = prev_idx + 1;
            for (const auto& e : entries) {
                if (idx <= follower.last_log_index()) {
                    if (follower.log[idx].term != e.term) {
                        follower.log.resize(idx);
                        follower.log.push_back(e);
                    }
                } else {
                    follower.log.push_back(e);
                }
                ++idx;
            }
            if (leader_commit > follower.commit_index) {
                follower.commit_index = std::min(leader_commit, follower.last_log_index());
                follower.apply_committed();
            }
            return true;
        }

    public:
        explicit RaftCluster(int n)
            : n_(n), nodes_(n), reachable_(n, std::vector<bool>(n, true)) {
            for (int i = 0; i < n_; ++i) nodes_[i].id = i;
        }

        void set_partition(const std::vector<int>& side_a, const std::vector<int>& side_b) {
            for (int a : side_a)
                for (int b : side_b)
                    reachable_[a][b] = reachable_[b][a] = false;
        }

        void heal_network() {
            for (int i = 0; i < n_; ++i)
                std::fill(reachable_[i].begin(), reachable_[i].end(), true);
        }

        bool trigger_election(int candidate_id) {
            Node& cand = nodes_[candidate_id];
            cand.current_term += 1;
            cand.role = Role::CANDIDATE;
            cand.voted_for = candidate_id;
            int votes = 1;

            for (int peer = 0; peer < n_; ++peer) {
                if (peer == candidate_id || !can_talk(candidate_id, peer)) continue;
                int reply_term = 0;
                bool granted = handle_request_vote(nodes_[peer], cand.current_term, candidate_id,
                                                   cand.last_log_index(), cand.last_log_term(), reply_term);
                if (reply_term > cand.current_term) {
                    cand.step_down(reply_term);
                    return false;
                }
                if (granted) ++votes;
            }
            if (cand.role == Role::CANDIDATE && votes >= majority()) {
                cand.role = Role::LEADER;
                cand.next_index.assign(n_, cand.last_log_index() + 1);
                cand.match_index.assign(n_, 0);
                cand.match_index[candidate_id] = cand.last_log_index();
                return true;
            }
            return false;
        }

        bool client_propose(int leader_id, const std::string& cmd) {
            Node& ldr = nodes_[leader_id];
            if (ldr.role != Role::LEADER) return false;
            ldr.log.push_back({ldr.current_term, cmd});
            ldr.match_index[leader_id] = ldr.last_log_index();
            return true;
        }

        void replicate_round(int leader_id) {
            Node& ldr = nodes_[leader_id];
            if (ldr.role != Role::LEADER) return;

            for (int peer = 0; peer < n_; ++peer) {
                if (peer == leader_id || !can_talk(leader_id, peer)) continue;
                for (;;) {
                    int prev_idx = ldr.next_index[peer] - 1;
                    int prev_term = ldr.log[prev_idx].term;
                    std::vector<LogEntry> suffix(ldr.log.begin() + ldr.next_index[peer], ldr.log.end());
                    int reply_term = 0;
                    bool ok = handle_append_entries(nodes_[peer], ldr.current_term, prev_idx, prev_term,
                                                    suffix, ldr.commit_index, reply_term);
                    if (reply_term > ldr.current_term) {
                        ldr.step_down(reply_term);
                        return;
                    }
                    if (ok) {
                        ldr.match_index[peer] = ldr.last_log_index();
                        ldr.next_index[peer] = ldr.last_log_index() + 1;
                        break;
                    } else {
                        ldr.next_index[peer] = std::max(1, ldr.next_index[peer] - 1);
                    }
                }
            }

            // Advance commit_index to highest N replicated on a majority in current term
            for (int N = ldr.last_log_index(); N > ldr.commit_index; --N) {
                if (ldr.log[N].term != ldr.current_term) continue;
                int count = 0;
                for (int i = 0; i < n_; ++i) if (ldr.match_index[i] >= N) ++count;
                if (count >= majority()) {
                    ldr.commit_index = N;
                    ldr.apply_committed();
                    break;
                }
            }

            // Broadcast updated commit_index to reachable followers
            for (int peer = 0; peer < n_; ++peer) {
                if (peer == leader_id || !can_talk(leader_id, peer)) continue;
                int prev_idx = ldr.last_log_index();
                int reply_term = 0;
                handle_append_entries(nodes_[peer], ldr.current_term, prev_idx, ldr.log[prev_idx].term,
                                      {}, ldr.commit_index, reply_term);
            }
        }

        const Node& node(int i) const { return nodes_[i]; }
    };

} // namespace raft_consensus

int main() {
    using namespace raft_consensus;
    std::cout << "============================================================\n";
    std::cout << "     Raft Distributed Consensus (Election & Log Replication)\n";
    std::cout << "============================================================\n\n";

    RaftCluster cluster(5);

    // 1. Node 0 wins election in Term 1 and commits 2 commands across all 5 nodes
    bool won0 = cluster.trigger_election(0);
    cluster.client_propose(0, "SET x = 10");
    cluster.client_propose(0, "SET y = 20");
    cluster.replicate_round(0);
    std::cout << "Term 1: Node 0 elected=" << (won0 ? "yes" : "no")
              << ", committed " << cluster.node(0).commit_index << " entries across 5 nodes.\n";

    // 2. Network split! Isolate {0, 1} (minority) from {2, 3, 4} (majority)
    cluster.set_partition({0, 1}, {2, 3, 4});
    // Old leader 0 accepts 2 uncommitted proposals on the minority side
    cluster.client_propose(0, "STALE_WRITE_A");
    cluster.client_propose(0, "STALE_WRITE_B");
    cluster.replicate_round(0);
    std::cout << "Split-brain: Old leader 0 (minority {0,1}) commit_index stayed at "
              << cluster.node(0).commit_index << " (cannot commit without majority!).\n";

    // Minority node 1 tries to win an election -> must FAIL (only 2/5 votes)
    bool won1_minority = cluster.trigger_election(1);

    // Majority node 2 starts election in higher term -> WINS with {2, 3, 4} (3/5 votes)
    bool won2_majority = cluster.trigger_election(2);
    cluster.client_propose(2, "SET x = 99");
    cluster.client_propose(2, "SET z = 42");
    cluster.replicate_round(2);
    std::cout << "Majority {2,3,4}: Node 2 elected=" << (won2_majority ? "yes" : "no")
              << ", committed index=" << cluster.node(2).commit_index << ".\n";

    // 3. Heal network partition: Node 0 & 1 must step down, truncate STALE_WRITE_A/B,
    //    and converge to Node 2's committed state machine!
    cluster.heal_network();
    // Stale node 0 with longer log (but older term) tries an election -> rejected by log-up-to-date check!
    bool stale0_election = cluster.trigger_election(0);
    cluster.replicate_round(2);

    bool ok = won0 && !won1_minority && won2_majority && !stale0_election;
    std::vector<std::string> expected_sm = {"SET x = 10", "SET y = 20", "SET x = 99", "SET z = 42"};
    for (int i = 0; i < 5; ++i) {
        if (cluster.node(i).applied_state_machine != expected_sm) ok = false;
        if (cluster.node(i).log.size() != 5) ok = false;
    }

    std::cout << "Healed cluster: all 5 nodes converged to state machine: [ ";
    for (const auto& cmd : cluster.node(0).applied_state_machine) std::cout << "\"" << cmd << "\" ";
    std::cout << "]\n\nSplit-brain safety, stale-log truncation & state-machine convergence: "
              << (ok ? "PASSED" : "FAILED") << "\n";
    return 0;
}
