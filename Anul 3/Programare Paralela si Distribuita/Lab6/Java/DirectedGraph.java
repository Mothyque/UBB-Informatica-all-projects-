import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Random;

public class DirectedGraph {
    public final int numVertices;
    public final List<List<Integer>> adj;

    public DirectedGraph(int n) {
        this.numVertices = n;
        this.adj = new ArrayList<>(n);
        for (int i = 0; i < n; i++) {
            this.adj.add(new ArrayList<>());
        }
    }

    public void addEdge(int u, int v) {
        if (u != v && !hasEdge(u, v)) {
            adj.get(u).add(v);
        }
    }

    public boolean hasEdge(int u, int v) {
        return adj.get(u).contains(v);
    }

    public static DirectedGraph generate(int n, int averageOutDegree, boolean guaranteeCycle) {
        return generate(n, averageOutDegree, guaranteeCycle, 42L);
    }

    public static DirectedGraph generate(int n, int averageOutDegree, boolean guaranteeCycle, long seed) {
        DirectedGraph g = new DirectedGraph(n);
        Random rng = new Random(seed);

        if (guaranteeCycle && n > 1) {
            List<Integer> perm = new ArrayList<>(n);
            for (int i = 0; i < n; i++) {
                perm.add(i);
            }
            Collections.shuffle(perm.subList(1, n), rng);

            for (int i = 0; i < n; i++) {
                int u = perm.get(i);
                int v = perm.get((i + 1) % n);
                g.addEdge(u, v);
            }
        }

        int targetEdges = n * averageOutDegree;
        int attempts = 0;
        int currentEdges = guaranteeCycle ? n : 0;

        while (currentEdges < targetEdges && attempts < targetEdges * 10) {
            int u = rng.nextInt(n);
            int v = rng.nextInt(n);
            if (u != v && !g.hasEdge(u, v)) {
                g.addEdge(u, v);
                currentEdges++;
            }
            attempts++;
        }

        for (int i = 0; i < n; i++) {
            Collections.shuffle(g.adj.get(i), rng);
        }

        return g;
    }
}