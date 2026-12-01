import java.util.List;
import java.util.Locale;

public class Main {
    private static boolean verifyCycle(DirectedGraph g, List<Integer> cycle, int startVertex) {
        if (cycle.size() != g.numVertices + 1) return false;
        if (cycle.get(0) != startVertex || cycle.get(cycle.size() - 1) != startVertex) return false;

        boolean[] seen = new boolean[g.numVertices];
        for (int i = 0; i < g.numVertices; i++) {
            int u = cycle.get(i);
            int v = cycle.get(i + 1);
            if (u < 0 || u >= g.numVertices || seen[u]) return false;
            if (!g.hasEdge(u, v)) return false;
            seen[u] = true;
        }
        return true;
    }

    public static void main(String[] args) {
        if (args.length < 3) {
            System.err.println("Usage: java Main <num_vertices> <avg_out_degree> <num_threads> [has_cycle: 1|0]");
            System.err.println("Example: java Main 22 4 8 1");
            System.exit(1);
        }

        int n = Integer.parseInt(args[0]);
        int outDegree = Integer.parseInt(args[1]);
        int threads = Integer.parseInt(args[2]);
        boolean guaranteeCycle = (args.length >= 4) ? (Integer.parseInt(args[3]) != 0) : true;

        DirectedGraph g = DirectedGraph.generate(n, outDegree, guaranteeCycle);
        HamiltonianForkJoinSolver solver = new HamiltonianForkJoinSolver(g, 0);

        long startNs = System.nanoTime();
        List<Integer> cycle = solver.solve(threads);
        long endNs = System.nanoTime();

        double elapsedMs = (endNs - startNs) / 1_000_000.0;

        System.out.printf(Locale.US, "[Java ForkJoinPool] N=%d | OutDeg=%d | Threads=%d | Time=%.3f ms",
                n, outDegree, threads, elapsedMs);

        if (!cycle.isEmpty()) {
            boolean valid = verifyCycle(g, cycle, 0);
            System.out.printf(" | Found=YES | Valid=%s%n", valid ? "PASSED" : "FAILED");
        } else {
            System.out.println(" | Found=NO (No Hamiltonian cycle exists)");
        }
    }
}