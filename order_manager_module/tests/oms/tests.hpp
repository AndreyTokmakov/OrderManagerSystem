/**============================================================================
Name        : tests.hpp
Created on  : 10.12.2026
Author      : Andrei Tokmakov
============================================================================**/

#pragma once

namespace oms::order_creation
{
    void testValidOrderCreation();
    void testOrderIdIncrement();
    void testMultipleOrdersCreation();
    void testOrderCreationEventPublished();
    void testCreateOrderCommandPublished();
    void testCreatedOrderHasZeroFilledQuantity();
    void testCreatedOrderHasNoExchangeOrderId();
    void testCreatedOrderIsOpen();
    void testOrderCreationDoesNotModifyPosition();
}


namespace oms::order_validation
{
    void testInvalidInstrument();
    void testInvalidQuantity();
    void testInvalidLimitPrice();
    void testNegativeQuantity();
    void testNegativeLimitPrice();
    void testValidMarketOrder();
    void testInvalidOrderType();
    void testInvalidTimeInForce();
    void testOrderIdNotConsumedOnValidationFailure();
}


namespace oms::risk_management
{
    void testMaxOrderQuantityExceeded();
    void testMaxOrderQuantityAccepted();
    void testMaxPositionQuantityExceeded();
    void testMaxPositionQuantityAccepted();
    void testMaxNotionalExceeded();
    void testMaxNotionalAccepted();
    void testRiskLimitsFromConfig();
    void testRiskRejectionEventPublished();
    void testRiskRejectionDoesNotCreateOrder();
    void testRiskRejectionDoesNotPublishExecutionCommand();
    void testOrderIdNotConsumedOnRiskRejection();
}

namespace oms::order_submission
{
    void testOrderSubmissionSuccess();
    void testOrderSubmissionRejected();
    void testOrderSubmissionExchangeOrderId();
    // void testOrderLifecycleSubmissionSuccess();
    void testOrderSubmissionEventPublished();
    void testSubmissionErrorHandling();
    void testUnknownOrderSubmission();
    void testDuplicateSubmissionResult();
    void testSubmissionClientOrderIdMismatch();
    void testDuplicateSubmissionConflictingExchangeOrderId();
    void testSubmissionResultDoesNotModifyOtherOrders();
}

namespace oms::execution_reports
{
    void testExecutionReportNew();
    void testPartialFill();
    void testFullFill();
    void testMultiplePartialFills();
    void testPartialFillThenFullFill();
    void testExecutionReportUnknownOrder();
    void testDuplicateExecutionReport();

    // Pending contract definition:
    // void testOutOfOrderExecutionReports();
    // void testTradeCorrection();
    // void testTradeCancel();

    void testExecutionReportSetsExchangeOrderId();
    void testExecutionReportStatusConsistency();
}

namespace oms::order_lifecycle
{
    void testCancelFilledOrder();
    void testCancelPartiallyFilledOrder();
    void testCancelStrategyOwnership();
    void testCancelUnknownOrder();
    void testCancelAlreadyCanceledOrder();
    void testCancelPendingNewOrder();
    void testPendingNewToNew();
    void testPendingNewToRejected();
    void testNewToPartiallyFilled();
    void testPartiallyFilledToFilled();
    void testNewToPendingCancel();
    void testPendingCancelToCanceled();
    void testPendingCancelToNew();
    void testNewToPendingReplace();
    void testPendingReplaceToNew();
    void testPendingReplaceRejected();
    void testTerminalStateImmutability();
    void testLateExecutionReportAfterCancel();
}

namespace oms::order_modification
{
    void TestReplaceOrderPrice();
    void TestReplaceOrderQuantity();
    void TestReplaceOrderPriceAndQuantity();
    void TestReplacePartiallyFilledOrder();
    void TestReplaceOrderRejected();
    void TestReplacePartiallyFilledOrderRejected();
    void TestReplaceOrderMultipleTimes();
    void TestReplaceUnknownOrder();
    void TestReplaceOrderWithoutChanges();
    void TestReplacePendingNewOrder();
    void TestReplacePendingCancelOrder();
    void TestReplaceCanceledOrder();
    void TestReplaceFilledOrder();
    void TestReplaceOrderStrategyOwnership();
    void TestReplaceOrderWithInvalidPrice();
    void TestReplaceOrderWithInvalidQuantity();
    void TestReplaceQuantityBelowFilledQuantity();
    void TestReplaceResponseWithMismatchedOrderId();
}