Group 48:
Aniket Ingle (230123005)
Aniket Raj (230123006)
Kedar Kisan (230123030)
Boda Hemanth Naik (230123018) 


Language used: C++

How to Compile and Run:
-----------------------------
1. Open terminal or command prompt in the folder containing main.cpp
2. Compile using:
   g++ -o ans main.cpp
3. Run using:
   ./ans
4. Check the generated file:
   output.txt

This file will contain:
   - Routing Tables (RIB) for all routers (R0–R3)
   - Label Forwarding Tables (LFIB) for all routers
   - MPLS Packet Forwarding Simulation trace for the FEC R0 → R3

Analysis Answers
-----------------------------
1.
The shortest path from R0 to R3 is R0 -> R2 -> R3 with a total cost of 30.
This was calculated using Dijkstra’s algorithm, where each router finds the minimum total cost to reach every other router.
From R0, there are two possible paths to R3:
R0 -> R1 -> R3 = 10 + 20 = 30
R0 -> R2 -> R3 = 20 + 10 = 30
Both have equal cost, but R0 selects R2 as the next hop.
Therefore, any packet from R0 to R3 will first go to R2, which is reflected in the routing table.
____________________________________________________________
2.
Label assignment in MPLS happens from the destination (downstream) router towards the source (upstream).
For the FEC (R0 -> R3), labels are assigned as follows:

R3 (Egress Router) assigns label 777 for this FEC and informs R2 to use this label for packets heading to it.

R2 (Transit Router) receives this information and creates an LFIB entry: (In-Label: 300) -> (Out-Label: 777, Next-Hop: R3).
R2 then allocates its own label 300 and advertises it to R0.

R0 (Ingress Router) receives this and creates its LFIB entry: (FEC: R0->R3) -> (Push Label 300, Send to R2).
This forms the Label Switched Path (LSP): R0 (Push 300) -> R2 (Swap 300->777) -> R3 (Pop 777).
______________________________________________________________
3.
Each router has an LFIB (Label Forwarding Information Base) that defines how it handles labeled packets.
For this simulation, the entries are:
R0 (Ingress): Push label 300 and send to R2.
R2 (Transit): Swap label 300 with 777 and send to R3.
R3 (Egress): Pop label 777 and deliver the packet locally.
These LFIB entries show how each router performs simple label-based operations instead of IP lookups,
which makes MPLS forwarding faster and more efficient.
___________________________________________________________________
4.
The packet forwarding simulation follows these steps:

At R0: The packet from R0 to R3 starts without any label. R0 checks its LFIB, pushes label 300, and sends the packet to R2.
Output: [R0] Packet for R3 (FEC: R0->R3). Pushing Label 300. Sending to R2.

At R2: The packet arrives with label 300. R2 checks its LFIB, swaps label 300 with 777, and forwards the packet to R3.
Output: [R2] Received packet with In-Label 300. Swapping for Out-Label 777. Sending to R3.

At R3: The packet arrives with label 777. R3 checks its LFIB, pops the label, and delivers the packet locally.
Output: [R3] Received packet with In-Label 777. Popping label. Packet delivered.
This sequence shows how the label changes at each hop until the packet reaches its destination.
___________________________________________________________________
5.
MPLS is faster and more efficient than traditional IP forwarding.
In IP routing, every router performs a longest-prefix match on the destination address, which takes time.
MPLS uses short, fixed-length labels instead, allowing constant-time lookups.
This results in faster packet forwarding, better scalability, and improved control over network traffic.
MPLS also supports features like Quality of Service (QoS) and Traffic Engineering,
allowing operators to optimize network performance and manage bandwidth more effectively.

The program generates an output.txt file containing three main parts:

Routing Tables (RIB) for all routers (R0–R3), showing destination, next hop, and total cost.

Label Forwarding Tables (LFIB) for R0, R2, and R3, listing label operations and next hops.

Packet Forwarding Simulation showing each step (Push, Swap, Pop) as the packet travels from R0 to R3.
This output demonstrates both the control plane (routing logic) and the data plane (label switching)


CONCLUSION:
the simulation clearly shows how MPLS works.
FEC considered: Traffic from R0 to R3.
Path: R0 -> R2 -> R3.
Labels used: 300 and 777.
Operations: R0 pushes label 300, R2 swaps 300->777, and R3 pops 777.
The total cost is 30, and the packet successfully reaches its destination.
This confirms that MPLS simplifies forwarding, reduces processing time, and improves overall network efficiency.


