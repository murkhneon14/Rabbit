import { NextResponse } from "next/server";
import crypto from "crypto";
import fs from "fs";
import path from "path";

const ORDERS_FILE = path.join(process.cwd(), "data", "orders.json");
const WEBHOOKS_LOG = path.join(process.cwd(), "data", "webhooks.json");

function ensureDataDir() {
    const dir = path.dirname(ORDERS_FILE);
    if (!fs.existsSync(dir)) {
        fs.mkdirSync(dir, { recursive: true });
    }
}

function readJSON(filePath: string) {
    ensureDataDir();
    if (!fs.existsSync(filePath)) {
        fs.writeFileSync(filePath, "[]", "utf-8");
        return [];
    }
    const data = fs.readFileSync(filePath, "utf-8");
    return JSON.parse(data);
}

function writeJSON(filePath: string, data: unknown[]) {
    ensureDataDir();
    fs.writeFileSync(filePath, JSON.stringify(data, null, 2), "utf-8");
}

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

        // Log all webhook events
        const webhookLogs = readJSON(WEBHOOKS_LOG);
        webhookLogs.push({
            event: eventType,
            payload: event.payload,
            receivedAt: new Date().toISOString(),
        });
        writeJSON(WEBHOOKS_LOG, webhookLogs);

        // Handle specific events
        switch (eventType) {
            case "payment.captured": {
                const payment = event.payload.payment.entity;
                const orderId = payment.order_id;
                const paymentId = payment.id;
                const amount = payment.amount / 100;

                console.log(
                    `Payment captured: ${paymentId} for order ${orderId}, amount: ₹${amount}`
                );

                // Update order status
                interface Order {
                    orderId: string;
                    status: string;
                    paymentId?: string;
                    paidAt?: string;
                    webhookVerified?: boolean;
                    capturedAmount?: number;
                    [key: string]: unknown;
                }
                const orders = readJSON(ORDERS_FILE);
                const orderIndex = orders.findIndex(
                    (o: Order) => o.orderId === orderId
                );
                if (orderIndex !== -1) {
                    orders[orderIndex].status = "captured";
                    orders[orderIndex].paymentId = paymentId;
                    orders[orderIndex].paidAt = new Date().toISOString();
                    orders[orderIndex].webhookVerified = true;
                    orders[orderIndex].capturedAmount = amount;
                    writeJSON(ORDERS_FILE, orders);
                }

                break;
            }

            case "payment.failed": {
                const payment = event.payload.payment.entity;
                const orderId = payment.order_id;

                console.log(`Payment failed for order ${orderId}`);

                interface Order {
                    orderId: string;
                    status: string;
                    failedAt?: string;
                    failureReason?: string;
                    [key: string]: unknown;
                }
                const orders = readJSON(ORDERS_FILE);
                const orderIndex = orders.findIndex(
                    (o: Order) => o.orderId === orderId
                );
                if (orderIndex !== -1) {
                    orders[orderIndex].status = "failed";
                    orders[orderIndex].failedAt = new Date().toISOString();
                    orders[orderIndex].failureReason =
                        payment.error_description || "Unknown error";
                    writeJSON(ORDERS_FILE, orders);
                }

                break;
            }

            case "order.paid": {
                const order = event.payload.order.entity;
                console.log(`Order paid: ${order.id}`);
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
