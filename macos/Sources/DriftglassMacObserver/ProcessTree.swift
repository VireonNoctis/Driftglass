import Foundation

struct ProcessRecord: Equatable {
    let pid: Int32
    let parentPID: Int32
    let executable: String
    let startTimeMicroseconds: UInt64

    var identity: String {
        "\(pid):\(startTimeMicroseconds)"
    }
}

enum ProcessTree {
    static func scoped(_ records: [ProcessRecord], targetPID: Int32) -> [ProcessRecord] {
        let childrenByParent = Dictionary(grouping: records, by: \.parentPID)
        var selectedPIDs: Set<Int32> = [targetPID]
        var pendingPIDs = [targetPID]
        var nextIndex = 0

        while nextIndex < pendingPIDs.count {
            let parentPID = pendingPIDs[nextIndex]
            nextIndex += 1

            for child in childrenByParent[parentPID] ?? [] {
                if selectedPIDs.insert(child.pid).inserted {
                    pendingPIDs.append(child.pid)
                }
            }
        }

        return records
            .filter { selectedPIDs.contains($0.pid) }
            .sorted { ($0.pid, $0.startTimeMicroseconds) < ($1.pid, $1.startTimeMicroseconds) }
    }
}
