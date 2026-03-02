import { NextResponse } from "next/server";
import Razorpay from "razorpay";

const razorpay = new Razorpay({
    key_id: process.env.RAZORPAY_KEY_ID || "",
    key_secret: process.env.RAZORPAY_KEY_SECRET || "",
});

export async function POST(request: Request) {
    try {
        const body = await request.json();
        const { amount, customerDetails } = body;

        if (!amount || !customerDetails) {
            return NextResponse.json(
                { error: "Missing required fields" },
                { status: 400 }
            );
        }

        // Validate customer details
        const { name, phone, address } = customerDetails;
        if (!name || !phone || !address?.line1 || !address?.city || !address?.state || !address?.pincode) {
            return NextResponse.json(
                { error: "Incomplete customer details" },
                { status: 400 }
            );
        }

        // Create Razorpay order
        const order = await razorpay.orders.create({
            amount: amount * 100, // Convert to paise
            currency: "INR",
            receipt: `rabbit_${Date.now()}`,
            notes: {
                customer_name: name,
                customer_phone: phone,
                customer_email: customerDetails.email || "",
                shipping_address_line1: address.line1,
                shipping_address_line2: address.line2 || "",
                shipping_city: address.city,
                shipping_state: address.state,
                shipping_pincode: address.pincode,
            },
        });

        // Log order for debugging (visible in Vercel logs)
        console.log("Order created:", {
            orderId: order.id,
            amount: amount,
            customer: name,
            phone: phone,
            city: address.city,
        });

        return NextResponse.json({
            orderId: order.id,
            amount: order.amount,
            currency: order.currency,
        });
    } catch (error: unknown) {
        console.error("Error creating order:", error);
        const message =
            error instanceof Error ? error.message : "Failed to create order";
        return NextResponse.json({ error: message }, { status: 500 });
    }
}
