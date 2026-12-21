import Foundation
import StoreKit

@objc(SupporterTransactions)
@MainActor
final class SupporterTransactions: NSObject {
    @objc(observe:changed:)
    static func observe(_ product: String, changed: @escaping (Bool) -> Void) {
        Task {
            for await update in Transaction.updates {
                guard case .verified(let transaction) = update, transaction.productID == product else { continue }
                changed(transaction.revocationDate == nil)
            }
        }
        Task { await refresh(product, changed) }
    }

    private static func refresh(_ product: String, _ changed: (Bool) -> Void) async {
        guard case .verified(let transaction)? = await Transaction.latest(for: product) else { return }
        changed(transaction.revocationDate == nil)
    }
}
