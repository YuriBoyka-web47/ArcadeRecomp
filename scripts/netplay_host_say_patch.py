# The same two small changes in a copy of cps2recomp's port/netplay.cpp (the Neo Geo launcher's and the CPS clone's):
# the host is asked before a player is let in, and can remove the other players.
import io, sys
p = sys.argv[1]
s = io.open(p, encoding='utf-8', newline='').read(); nl = '\r\n' if '\r\n' in s else '\n'
if 'arcaderecomp::Admit' in s: print('already there'); sys.exit(0)
def rep(a, b):
    global s
    a = a.replace('\n', nl); b = b.replace('\n', nl)
    assert s.count(a) == 1, (a[:70], s.count(a)); s = s.replace(a, b)
rep('''using namespace cps2recomp;

namespace port {
''', '''using namespace cps2recomp;

// ArcadeRecomp change (with the fixed joining port below, the only ones in this file; the rest is cps2recomp's):
// the host has a say in who plays. Both are answered by the program this file is built into (the Neo Geo launcher:
// ngl_net.cpp; a CPS game: port/host_say.cpp).
namespace arcaderecomp {
// Hosting, a player who is not in the match yet (the name their hello gave, and where it came from, as a key).
// 0: the host has not answered yet (nothing is sent back: they keep asking); 1: let in; -1: turned away by the host;
// -2: turned away because the match is only for people the host knows.
int Admit(const std::string &name, const std::string &from);
// Hosting, the match on: whether the host asked for the other players to be removed (asked once: true once)
bool KickAsked();
}

namespace port {
''')
rep('''                    why = "That match has room for one more player, and this machine has two (People at this machine, on the Online page).";
                }
''', '''                    why = "That match has room for one more player, and this machine has two (People at this machine, on the Online page).";
                }
                if (why.empty() && !link) { // (ArcadeRecomp: the host is asked first)
                    const int answer = arcaderecomp::Admit(name, std::string(reinterpret_cast<const char *>(from.storage.data()), static_cast<size_t>(from.length)));
                    if (answer == 0) {
                        continue;
                    }
                    if (answer < 0) {
                        why = answer == -2 ? "This match is only for people the host has played with before." : "The host did not let you in.";
                        if (theirTicket && tickets[theirTicket] != kWent) { // (their place at the service is free again)
                            gone.push_back(theirTicket);
                            tickets[theirTicket] = kWent;
                            askedAt = 0; // (the service told at the next turn)
                        }
                    }
                }
''')
rep('''bool Netplay::Ready(uint64_t frame) {
    SendHeld();
''', '''bool Netplay::Ready(uint64_t frame) {
    if (settings.hosting && ended.empty() && !links.empty() && arcaderecomp::KickAsked()) { // (ArcadeRecomp)
        End("The host removed you from the match.", true, nullptr);
        // (the host's own side reads its own words, and it is no failure there)
        ended = links.size() > 1 ? "You removed the other players. The match is over." : "You removed the other player. The match is over.";
        failed = false;
    }
    SendHeld();
''')
io.open(p, 'w', encoding='utf-8', newline='').write(s)
print('patched', p)
