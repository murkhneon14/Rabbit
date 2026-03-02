import { NextResponse } from "next/server";
import crypto from "crypto";

export async function POST(request: Request) {
    try {
        const body = await request.json();
        const { razorpay_order_id, razorpay_payment_id, razorpay_signature } = body;

        if (!razorpay_order_id || !razorpay_payment_id || !razorpay_signature) {
            return NextResponse.json(
                { error: "Missing payment details", verified: false },
                { status: 400 }
            );
        }

        // Verify signature
        const keySecret = process.env.RAZORPAY_KEY_SECRET || "";
        const generatedSignature = crypto
            .createHmac("sha256", keySecret)
            .update(`${razorpay_order_id}|${razorpay_payment_id}`)
            .digest("hex");

        const isValid = generatedSignature === razorpay_signature;

        if (isValid) {
            console.log("Payment verified:", {
                orderId: razorpay_order_id,
                paymentId: razorpay_payment_id,
                verifiedAt: new Date().toISOString(),
            });

            return NextResponse.json({
                verified: true,
                message: "Payment verified successfully",
            });
        } else {
            console.error("Payment verification failed - signature mismatch:", {
                orderId: razorpay_order_id,
                paymentId: razorpay_payment_id,
            });

            return NextResponse.json(
                {
                    verified: false,
                    error: "Payment signature verification failed",
                },
                { status: 400 }
            );
        }
    } catch (error: unknown) {
        console.error("Error verifying payment:", error);
        const message =
            error instanceof Error ? error.message : "Verification failed";
        return NextResponse.json(
            { error: message, verified: false },
            { status: 500 }
        );
    }
}
