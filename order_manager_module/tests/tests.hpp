/**============================================================================
Name        : tests.hpp
Created on  : 10.12.2026
Author      : Andrei Tokmakov
============================================================================**/

#pragma once

void testInvalidInstrument();
void testInvalidQuantity();
void testInvalidLimitPrice();
void testNegativeQuantity();
void testNegativeLimitPrice();
void testValidMarketOrder();
void testInvalidOrderType();
void testInvalidTimeInForce();
void testOrderIdNotConsumedOnValidationFailure();


void testValidOrderCreation();
void testOrderIdIncrement();
void testMultipleOrdersCreation();
void testOrderCreationEventPublished();
void testCreateOrderCommandPublished();
void testCreatedOrderHasZeroFilledQuantity();
void testCreatedOrderHasNoExchangeOrderId();
void testCreatedOrderIsOpen();
void testOrderCreationDoesNotModifyPosition();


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