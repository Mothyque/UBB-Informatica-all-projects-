import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.concurrent.ForkJoinPool;
import java.util.concurrent.RecursiveTask;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.Collections;

public class HamiltonianForkJoinSolver {
    private final DirectedGraph graph;
    private final int startVertex;
    private final int maxParallelDepth;

    public HamiltonianForkJoinSolver(DirectedGraph graph, int startVertex) {
        this(graph, startVertex, 5);
    }

    public HamiltonianForkJoinSolver(DirectedGraph graph, int startVertex, int maxParallelDepth) {
        this.graph = graph;
        this.startVertex = startVertex;
        this.maxParallelDepth = maxParallelDepth;
    }

    public List<Integer> solve(int numThreads) {
        if (graph.numVertices == 0) {
            return Collections.emptyList();
        }
        if (graph.numVertices == 1) {
            return graph.hasEdge(startVertex, startVertex)
                    ? Arrays.asList(startVertex, startVertex)
                    : Collections.emptyList();
        }

        AtomicBoolean found = new AtomicBoolean(false);
        List<Integer> initialPath = new ArrayList<>();
        initialPath.add(startVertex);

        boolean[] initialVisited = new boolean[graph.numVertices];
        initialVisited[startVertex] = true;

        ForkJoinPool pool = new ForkJoinPool(numThreads);
        try {
            HamiltonianTask rootTask = new HamiltonianTask(startVertex, initialPath, initialVisited, 0, found);
            List<Integer> result = pool.invoke(rootTask);
            return result != null ? result : new ArrayList<>();
        } finally {
            pool.shutdown();
        }
    }

    private class HamiltonianTask extends RecursiveTask<List<Integer>> {
        private final int current;
        private final List<Integer> path;
        private final boolean[] visited;
        private final int depth;
        private final AtomicBoolean found;

        HamiltonianTask(int current, List<Integer> path, boolean[] visited, int depth, AtomicBoolean found) {
            this.current = current;
            this.path = path;
            this.visited = visited;
            this.depth = depth;
            this.found = found;
        }

        @Override
        protected List<Integer> compute() {
            if (found.get()) {
                return null;
            }

            if (path.size() == graph.numVertices) {
                if (graph.hasEdge(current, startVertex)) {
                    if (found.compareAndSet(false, true)) {
                        List<Integer> cycle = new ArrayList<>(path);
                        cycle.add(startVertex);
                        return cycle;
                    }
                }
                return null;
            }

            if (depth >= maxParallelDepth) {
                return searchSequential(current, path, visited);
            }

            List<HamiltonianTask> subtasks = new ArrayList<>();
            for (int next : graph.adj.get(current)) {
                if (!visited[next]) {
                    List<Integer> nextPath = new ArrayList<>(path);
                    nextPath.add(next);

                    boolean[] nextVisited = Arrays.copyOf(visited, visited.length);
                    nextVisited[next] = true;

                    HamiltonianTask task = new HamiltonianTask(next, nextPath, nextVisited, depth + 1, found);
                    subtasks.add(task);
                }
            }

            if (subtasks.isEmpty()) {
                return null;
            }

            for (int i = 0; i < subtasks.size() - 1; i++) {
                subtasks.get(i).fork();
            }

            List<Integer> validResult = subtasks.get(subtasks.size() - 1).compute();

            for (int i = subtasks.size() - 2; i >= 0; i--) {
                List<Integer> subResult = subtasks.get(i).join();
                if (validResult == null && subResult != null) {
                    validResult = subResult;
                }
            }

            return validResult;
        }

        private List<Integer> searchSequential(int curr, List<Integer> currPath, boolean[] currVisited) {
            if (found.get()) {
                return null;
            }

            if (currPath.size() == graph.numVertices) {
                if (graph.hasEdge(curr, startVertex)) {
                    if (found.compareAndSet(false, true)) {
                        List<Integer> cycle = new ArrayList<>(currPath);
                        cycle.add(startVertex);
                        return cycle;
                    }
                }
                return null;
            }

            for (int next : graph.adj.get(curr)) {
                if (found.get()) {
                    return null;
                }
                if (!currVisited[next]) {
                    currVisited[next] = true;
                    currPath.add(next);

                    List<Integer> res = searchSequential(next, currPath, currVisited);
                    if (res != null) {
                        return res;
                    }

                    currPath.remove(currPath.size() - 1);
                    currVisited[next] = false;
                }
            }
            return null;
        }
    }
}