import { NextResponse } from "next/server";
import crypto from "crypto";

export async function POST(request: Request) {
    try {
        // Read raw body for signature verification
        const rawBody = await request.text();
        const signature = request.headers.get("x-razorpay-signature");

        if (!signature) {
            console.error("Webhook: Missing signature header");
            return NextResponse.json(
                { error: "Missing signature" },
                { status: 400 }
            );
        }

        // Verify webhook signature
        const webhookSecret = process.env.RAZORPAY_WEBHOOK_SECRET || "";
        const expectedSignature = crypto
            .createHmac("sha256", webhookSecret)
            .update(rawBody)
            .digest("hex");

        if (expectedSignature !== signature) {
            console.error("Webhook: Signature mismatch");
            return NextResponse.json(
                { error: "Invalid signature" },
                { status: 400 }
            );
        }

        // Parse the event
        const event = JSON.parse(rawBody);
        const eventType = event.event;

        console.log(`Webhook received: ${eventType}`);

        // Handle specific events
        switch (eventType) {
            case "payment.captured": {
                const payment = event.payload.payment.entity;
                console.log("💰 Payment captured:", {
                    paymentId: payment.id,
                    orderId: payment.order_id,
                    amount: `₹${payment.amount / 100}`,
                    email: payment.email,
                    contact: payment.contact,
                    method: payment.method,
                    notes: payment.notes,
                    capturedAt: new Date().toISOString(),
                });
                break;
            }

            case "payment.failed": {
                const payment = event.payload.payment.entity;
                console.log("❌ Payment failed:", {
                    orderId: payment.order_id,
                    error: payment.error_description,
                    failedAt: new Date().toISOString(),
                });
                break;
            }

            case "order.paid": {
                const order = event.payload.order.entity;
                console.log("✅ Order paid:", {
                    orderId: order.id,
                    amount: `₹${order.amount / 100}`,
                    notes: order.notes,
                    paidAt: new Date().toISOString(),
                });
                break;
            }

            default:
                console.log(`Unhandled webhook event: ${eventType}`);
        }

        // Always return 200 to acknowledge receipt
        return NextResponse.json({ status: "ok" });
    } catch (error: unknown) {
        console.error("Webhook processing error:", error);
        // Still return 200 to prevent Razorpay from retrying
        return NextResponse.json({ status: "ok" });
    }
}
